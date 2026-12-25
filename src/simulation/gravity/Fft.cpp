#include "Gravity.h"
#include "Config.h"
#include "prefs/GlobalPrefs.h"
#include "SimulationConfig.h"
#include <cstring>
#include <cmath>
#include <complex>
#include <memory>
#include <fftw3.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <future>
#include <new>

// DFT is cyclic in nature; gravity would wrap around sort of like in loop mode without the 2x here;
// in fact it still does, it's just not as visible. the arrays are 2x as big along all dimensions as normal cell maps
struct GravitySize
{
	Vec2<int> cells;
	Vec2<int> blocks = cells == CELLS ? cells * 2 : Vec2{ FastSize(cells.X * 2), FastSize(cells.Y * 2) };
	Vec2<int> massOffset = blocks - cells;

	// https://www.fftw.org/fftw3_doc/Multi_002dDimensional-DFTs-of-Real-Data.html#Multi_002dDimensional-DFTs-of-Real-Data
	int transSize = (blocks.X / 2 + 1) * blocks.Y;

	// blocks.X * blocks.Y is size of data array, scaling needed because FFTW calculates an unnormalized DFT
	float scaleFactor = -float(M_GRAV) / (blocks.X * blocks.Y);

	// The next size that only has small factors, others can take several times as long.
	static int FastSize(int size)
	{
		for (size += size % 2; ; size += 2)
		{
			auto rest = size;
			for (auto factor : { 2, 3, 5, 7 })
			{
				while (rest % factor == 0)
				{
					rest /= factor;
				}
			}
			if (rest == 1)
			{
				return size;
			}
		}
	}
};

static_assert(sizeof(std::complex<float>) == sizeof(fftwf_complex));
struct FftwArrayDeleter        { void operator ()(float               ptr[]) const { fftwf_free(ptr);         } };
struct FftwComplexArrayDeleter { void operator ()(std::complex<float> ptr[]) const { fftwf_free(ptr);         } };

// Making and destroying plans is the only thing in FFTW that can't be done by several threads at once.
static std::mutex planMx;
struct FftwPlanDeleter
{
	void operator ()(fftwf_plan ptr) const
	{
		std::lock_guard lk(planMx);
		fftwf_destroy_plan(ptr);
	}
};
using  FftwArrayPtr        = std::unique_ptr<float                              [], FftwArrayDeleter       >;
using  FftwComplexArrayPtr = std::unique_ptr<std::complex<float>                [], FftwComplexArrayDeleter>;
using  FftwPlanPtr         = std::unique_ptr<std::remove_pointer<fftwf_plan>::type, FftwPlanDeleter        >;
FftwArrayPtr FftwArray(size_t size)
{
	auto *ptr = reinterpret_cast<float *>(fftwf_malloc(size * sizeof(float)));
	if (!ptr)
	{
		throw std::bad_alloc();
	}
	return FftwArrayPtr(ptr);
}
FftwComplexArrayPtr FftwComplexArray(size_t size)
{
	auto *ptr = reinterpret_cast<std::complex<float> *>(fftwf_malloc(size * sizeof(std::complex<float>)));
	if (!ptr)
	{
		throw std::bad_alloc();
	}
	return FftwComplexArrayPtr(ptr);
}

struct GravityWorker : public GravitySize
{
	FftwArrayPtr                            massBig , forceXBig , forceYBig ;
	FftwComplexArrayPtr kernelXT, kernelYT, massBigT, forceXBigT, forceYBigT;
	FftwPlanPtr massForward, forceXInverse, forceYInverse;
	bool planMeasure;
	std::atomic<bool> abandoned = false; // nobody needs this any more, only matters during Init

	std::thread thr;
	bool working = false;
	bool shouldStop = false;
	std::mutex stateMx;
	std::condition_variable stateCv;

	GravityInput gravIn;
	GravityOutput gravOut;
	bool copyGravOut = false;
	bool exchanged = false;

	GravityWorker(Vec2<int> newCells) : GravitySize{ newCells }, gravIn(newCells), gravOut(newCells)
	{
		// Planning carefully takes much longer for big worlds, whose size may soon change again.
		planMeasure = cells == CELLS && GlobalPrefs::Ref().Get("FftwPlanMeasure", FFTW_PLAN_MEASURE);
	}
	~GravityWorker();

	void Init();
	void Work();
	void Wait();
	void Stop();
	void Dispatch();
};

GravityWorker::~GravityWorker()
{
	if (thr.joinable())
	{
		Wait();
		Stop();
	}
}

void GravityWorker::Dispatch()
{
	{
		std::unique_lock lk(stateMx);
		working = true;
	}
	stateCv.notify_one();
}

void GravityWorker::Stop()
{
	{
		std::unique_lock lk(stateMx);
		shouldStop = true;
	}
	stateCv.notify_one();
	thr.join();
}

void GravityWorker::Wait()
{
	std::unique_lock lk(stateMx);
	stateCv.wait(lk, [this]() {
		return !working;
	});
}

void GravityWorker::Work()
{
	{
		auto massBigP = MakePlane(blocks, massBig.get());
		for (auto p : cells.OriginRect())
		{
			// used to be a membwand but we'd need a new buffer for this,
			// not worth it just to make this unalinged copy faster
			massBigP[p + massOffset] = gravIn.mask[p] ? gravIn.mass[p] : 0.f;
		}
	}
	fftwf_execute(massForward.get());
	{
		// https://en.wikipedia.org/wiki/Convolution_theorem
		for (int i = 0; i < transSize; ++i)
		{
			forceXBigT[i] = massBigT[i] * kernelXT[i];
			forceYBigT[i] = massBigT[i] * kernelYT[i];
		}
	}
	fftwf_execute(forceXInverse.get());
	fftwf_execute(forceYInverse.get());
	{
		auto forceXBigP = MakePlane(blocks, forceXBig.get());
		auto forceYBigP = MakePlane(blocks, forceYBig.get());
		for (auto p : cells.OriginRect())
		{
			// similarly
			gravOut.forceX[p] = gravIn.mask[p] ? forceXBigP[p] : 0;
			gravOut.forceY[p] = gravIn.mask[p] ? forceYBigP[p] : 0;
		}
	}
}

void GravityWorker::Init()
{
	//select best algorithm, could use FFTW_PATIENT or FFTW_EXHAUSTIVE but that increases the time taken to plan, and I don't see much increase in execution speed
	auto fftwPlanFlags = planMeasure ? FFTW_MEASURE : FFTW_ESTIMATE;

	//use fftw malloc function to ensure arrays are aligned, to get better performance
	kernelXT = FftwComplexArray(transSize);
	kernelYT = FftwComplexArray(transSize);
	massBig = FftwArray(blocks.X * blocks.Y);
	massBigT = FftwComplexArray(transSize);
	forceXBig = FftwArray(blocks.X * blocks.Y);
	forceYBig = FftwArray(blocks.X * blocks.Y);
	forceXBigT = FftwComplexArray(transSize);
	forceYBigT = FftwComplexArray(transSize);

	auto kernelXRaw = FftwArray(blocks.X * blocks.Y);
	auto kernelYRaw = FftwArray(blocks.X * blocks.Y);
	FftwPlanPtr kernelXForward, kernelYForward;
	{
		std::lock_guard lk(planMx);
		if (abandoned)
		{
			return;
		}
		massForward = FftwPlanPtr(fftwf_plan_dft_r2c_2d(blocks.Y, blocks.X, massBig.get(), reinterpret_cast<fftwf_complex *>(massBigT.get()), fftwPlanFlags));
		forceXInverse = FftwPlanPtr(fftwf_plan_dft_c2r_2d(blocks.Y, blocks.X, reinterpret_cast<fftwf_complex *>(forceXBigT.get()), forceXBig.get(), fftwPlanFlags));
		forceYInverse = FftwPlanPtr(fftwf_plan_dft_c2r_2d(blocks.Y, blocks.X, reinterpret_cast<fftwf_complex *>(forceYBigT.get()), forceYBig.get(), fftwPlanFlags));

		kernelXForward = FftwPlanPtr(fftwf_plan_dft_r2c_2d(blocks.Y, blocks.X, kernelXRaw.get(), reinterpret_cast<fftwf_complex *>(kernelXT.get()), fftwPlanFlags));
		kernelYForward = FftwPlanPtr(fftwf_plan_dft_r2c_2d(blocks.Y, blocks.X, kernelYRaw.get(), reinterpret_cast<fftwf_complex *>(kernelYT.get()), fftwPlanFlags));
	}
	auto kernelX = MakePlane(blocks, kernelXRaw.get());
	auto kernelY = MakePlane(blocks, kernelYRaw.get());
	//calculate velocity map caused by a point mass
	for (auto p : blocks.OriginRect())
	{
		auto d = p - cells;
		if (d == Vec2{ 0, 0 })
		{
			kernelX[p] = 0.f;
			kernelY[p] = 0.f;
		}
		else
		{
			auto distance = std::hypot(float(d.X), float(d.Y));
			kernelX[p] = scaleFactor * d.X / std::pow(distance, 3.f);
			kernelY[p] = scaleFactor * d.Y / std::pow(distance, 3.f);
		}
	}

	//transform point mass velocity maps
	fftwf_execute(kernelXForward.get());
	fftwf_execute(kernelYForward.get());

	//clear padded gravmap
	std::fill(massBig.get(), massBig.get() + blocks.X * blocks.Y, 0.f);

	if (abandoned)
	{
		return;
	}

	thr = std::thread([this]() {
		while (true)
		{
			{
				std::unique_lock lk(stateMx);
				stateCv.wait(lk, [this]() {
					return working || shouldStop;
				});
				if (shouldStop)
				{
					break;
				}
			}
			Work();
			{
				std::unique_lock lk(stateMx);
				working = false;
			}
			stateCv.notify_one();
		}
	});
}

struct GravityImpl : public Gravity
{
	// Shared with the thread that prepares it, which may still be at it when this is destroyed.
	std::shared_ptr<GravityWorker> worker;
	std::shared_future<bool> ready; // false if there was not enough memory

	~GravityImpl()
	{
		if (worker)
		{
			worker->abandoned = true;
		}
	}

	void Prepare(bool wait)
	{
		auto init = [](GravityWorker &worker) {
			try
			{
				worker.Init();
				return true;
			}
			catch (const std::bad_alloc &)
			{
				return false;
			}
		};
		std::promise<bool> promise;
		ready = promise.get_future().share();
		if (wait)
		{
			promise.set_value(init(*worker));
			return;
		}
		std::thread([init, worker = worker, promise = std::move(promise)]() mutable {
			promise.set_value(init(*worker));
		}).detach();
	}
};

void Gravity::Exchange(GravityOutput &gravOut, GravityInput &gravIn, bool forceRecalc, bool wait)
{
	auto *impl = static_cast<GravityImpl *>(this);
	auto *worker = impl->worker.get();

	// lazy init, this takes a noticeable amount of time
	auto standard = worker->cells == CELLS;
	wait = wait || standard;
	if (!impl->ready.valid())
	{
		impl->Prepare(wait);
	}
	if (!wait && impl->ready.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
	{
		return; // gravOut stays as it is until then
	}
	if (!impl->ready.get())
	{
		return;
	}

	worker->Wait();

	// take output
	if (worker->copyGravOut)
	{
		worker->copyGravOut = false;
		std::swap(gravOut, worker->gravOut);
	}

	// pass input (but same input => same output)
	if (forceRecalc || (!worker->exchanged && !standard) ||
	    std::memcmp(worker->gravIn.mass.data(), gravIn.mass.data(), gravIn.mass.Base.size() * sizeof(float)) ||
	    std::memcmp(worker->gravIn.mask.data(), gravIn.mask.data(), gravIn.mask.Base.size() * sizeof(uint32_t)))
	{
		worker->copyGravOut = true;
		worker->exchanged = true;
		std::swap(gravIn.mass, worker->gravIn.mass);
		worker->gravIn.mask = gravIn.mask;
		worker->Dispatch();
	}
}

GravityPtr Gravity::Create(Vec2<int> cells)
{
	auto *impl = new GravityImpl();
	auto ptr = GravityPtr(impl);
	impl->worker = std::make_shared<GravityWorker>(cells);
	return ptr;
}

void GravityDeleter::operator ()(Gravity *ptr) const
{
	delete static_cast<GravityImpl *>(ptr);
}
