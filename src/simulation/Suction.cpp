#include "Simulation.h"
#include "ElementClasses.h"
#include "SimulationData.h"
#include <algorithm>
#include <array>
#include <tuple>
#include <vector>

bool Simulation::IsLiquidExposed(int x, int y) const
{
	return !pmap[y - 1][x] && !IsWallBlocking(x, y - 1, PT_WATR) && (noAir.empty() || !noAir[(y - 1) * xres + x]);
}

// Water in a full tube does not leave a gap behind when it flows away, it pulls more water along; this
// is how siphons work. Here, a gap is a group of empty pixels that liquid has just left. If there is any
// other empty pixel next to them, air gets in instead and nothing happens. Gaps are filled with liquid from the highest surface of the same body of liquid that is exposed to air.
void Simulation::FillLiquidGaps()
{
	constexpr auto maxGap = size_t(2000); // pixels
	auto &elements = SimulationData::CRef().elements;

	auto size = size_t(xres * yres);
	if (noAir.size() != size)
	{
		noAir.assign(size, 0);
	}
	auto index = [this](Vec2<int> p) {
		return size_t(p.Y * xres + p.X);
	};
	auto isLiquid = [this, &elements](Vec2<int> p) {
		return pmap[p.Y][p.X] && elements[TYP(pmap[p.Y][p.X])].Falldown == 2;
	};
	std::vector<Vec2<int>> left; // where liquid was in the last frame
	for (auto p : liquidPixels)
	{
		if (!pmap[p.Y][p.X])
		{
			left.push_back(p);
		}
		else if (!isLiquid(p))
		{
			noAir[index(p)] = 0;
		}
	}
	liquidPixels.clear();
	for (int i = 0; i < parts.active; i++)
	{
		if (parts[i].type && elements[parts[i].type].Falldown == 2)
		{
			auto p = Vec2{ int(parts[i].x + 0.5f), int(parts[i].y + 0.5f) };
			if (InBounds(p.X, p.Y))
			{
				noAir[index(p)] = 1;
				liquidPixels.push_back(p);
			}
		}
	}
	if (left.empty())
	{
		return;
	}

	constexpr std::array<Vec2<int>, 4> sides = {{ { 0, -1 }, { -1, 0 }, { 1, 0 }, { 0, 1 } }};
	auto area = RectSized(Vec2{ CELL, CELL }, res - Vec2{ 2 * CELL, 2 * CELL }); // particles are destroyed outside of it
	std::vector<char> visited(size, 0);
	std::vector<Vec2<int>> gap, body;

	std::vector<int> labels(size, -1); // which body of liquid a pixel belongs to
	std::vector<std::vector<Vec2<int>>> surfaces; // of each body, highest last
	std::vector<Vec2<int>> toVisit;
	auto findSurface = [&](Vec2<int> first) {
		if (labels[index(first)] != -1)
		{
			return labels[index(first)];
		}
		auto label = int(surfaces.size());
		auto &surface = surfaces.emplace_back();
		labels[index(first)] = label;
		toVisit.assign(1, first);
		while (!toVisit.empty())
		{
			auto p = toVisit.back();
			toVisit.pop_back();
			if (IsLiquidExposed(p.X, p.Y))
			{
				surface.push_back(p);
			}
			for (auto side : sides)
			{
				auto q = p + side;
				if (area.Contains(q) && labels[index(q)] == -1 && isLiquid(q))
				{
					labels[index(q)] = label;
					toVisit.push_back(q);
				}
			}
		}
		std::sort(surface.begin(), surface.end(), [](auto one, auto other) {
			return std::tie(one.Y, one.X) > std::tie(other.Y, other.X);
		});
		return label;
	};
	for (auto start : left)
	{
		if (visited[index(start)] || !area.Contains(start))
		{
			continue;
		}
		gap.assign(1, start);
		body.clear();
		visited[index(start)] = 1;
		auto airGetsIn = false;
		for (size_t n = 0; n < gap.size(); n++)
		{
			for (auto side : sides)
			{
				auto p = gap[n] + side;
				if (!area.Contains(p))
				{
					airGetsIn = true;
					continue;
				}
				if (visited[index(p)])
				{
					continue;
				}
				if (isLiquid(p))
				{
					body.push_back(p);
				}
				else if (side.Y == 1)
				{
					continue; // air does not climb up a tube that liquid is falling out of
				}
				else if (!pmap[p.Y][p.X] && !IsWallBlocking(p.X, p.Y, PT_WATR))
				{
					if (!noAir[index(p)])
					{
						airGetsIn = true;
						continue;
					}
					visited[index(p)] = 1;
					gap.push_back(p);
				}
			}
			if (gap.size() > maxGap)
			{
				airGetsIn = true;
			}
			if (airGetsIn)
			{
				break;
			}
		}
		if (airGetsIn)
		{
			for (auto p : gap)
			{
				noAir[index(p)] = 0;
			}
			continue;
		}
		if (body.empty())
		{
			continue;
		}

		std::vector<int> touched;
		for (auto p : body)
		{
			auto label = findSurface(p);
			if (std::find(touched.begin(), touched.end(), label) == touched.end())
			{
				touched.push_back(label);
			}
		}
		std::stable_sort(gap.begin(), gap.end(), [](auto one, auto other) {
			return one.Y > other.Y;
		});
		for (auto &to : gap)
		{
			std::vector<Vec2<int>> *highest = nullptr;
			for (auto label : touched)
			{
				if (auto &surface = surfaces[label]; !surface.empty() && (!highest || surface.back().Y < highest->back().Y))
				{
					highest = &surface;
				}
			}
			if (!highest)
			{
				break;
			}
			auto from = highest->back();
			highest->pop_back();
			auto r = pmap[from.Y][from.X];
			if (!r || !eval_move(TYP(r), to.X, to.Y, nullptr))
			{
				continue;
			}
			move(ID(r), from.X, from.Y, float(to.X), float(to.Y));
			noAir[index(to)] = 1;
			liquidPixels.push_back(to);
			to = Vec2{ -1, -1 };
		}
		// Try again in the next frame.
		for (auto p : gap)
		{
			if (p.X >= 0)
			{
				liquidPixels.push_back(p);
			}
		}
	}
}
