#include "Air.h"
#include "Simulation.h"
#include "ElementClasses.h"
#include "common/tpt-rand.h"
#include <cmath>
#include <algorithm>
#include <bit>

void Air::make_kernel(void) //used for velocity
{
	float s = 0.0f;
	for (auto j=-1; j<2; j++)
	{
		for (auto i=-1; i<2; i++)
		{
			kernel[(i+1)+3*(j+1)] = expf(-2.0f*(i*i+j*j));
			s += kernel[(i+1)+3*(j+1)];
		}
	}
	s = 1.0f / s;
	for (auto j=-1; j<2; j++)
	{
		for (auto i=-1; i<2; i++)
		{
			kernel[(i+1)+3*(j+1)] *= s;
		}
	}
}

// Version of vorticity used for rendering
float Air::vorticity(const RenderableSimulation & sm, int y, int x)
{
	auto &vx = sm.vx;
	auto &vy = sm.vy;

	if (x > 1 && x < sm.xcells-2 && y > 1 && y < sm.ycells-2)
	{
		// dvy/dx - dvx/dy
		auto dvydx = vy[y][x+1] - vy[y][x-1];
		auto dvxdy = vx[y+1][x] - vx[y-1][x];
		return (dvydx - dvxdy)*0.5f;
	}
	else
		return 0.0f;
}

// Version of vorticity which takes bmap_blockair into account
template<int constantXCells, int constantYCells>
static float vorticityBmap(const Simulation & sm, int y, int x)
{
	const int xcells = constantXCells ? constantXCells : sm.xcells;
	const int ycells = constantYCells ? constantYCells : sm.ycells;
	auto &vx = sm.vx;
	auto &vy = sm.vy;
	auto &bmap = sm.air->bmap_blockair;

	if (x > 1 && x < xcells-2 && y > 1 && y < ycells-2)
	{
		// dvy/dx - dvx/dy
		auto dvydx = (bmap[y][x] || bmap[y][x+1] || bmap[y][x-1]) ? 0.0f : vy[y][x+1] - vy[y][x-1];
		auto dvxdy = (bmap[y][x] || bmap[y+1][x] || bmap[y-1][x]) ? 0.0f : vx[y+1][x] - vx[y-1][x];
		return (dvydx - dvxdy)*0.5f;
	}
	else
		return 0.0f;
}

void Air::Clear()
{
	collectEffects = false;
	sim.pv.Fill(edgePressure);
	sim.vx.Fill(edgeVelocityX);
	sim.vy.Fill(edgeVelocityY);
}

void Air::ClearAirH()
{
	sim.hv.Fill(ambientAirTemp);
}

// Used when updating temp or velocity from far away
const float advDistanceMult = 0.7f;

void Air::WorldResized()
{
	emptyTiles.Fill(0);
}

void Air::FindActiveTiles(bool heat)
{
	auto count = Vec2{ (sim.xcells + tileSize - 1) / tileSize, (sim.ycells + tileSize - 1) / tileSize };
	if (busyTiles.Size() != count)
	{
		busyTiles = Map2D<unsigned char>(count);
		activeTiles = Map2D<unsigned char>(count);
		emptyTiles = Map2D<unsigned char>(count);
	}
	// Compares bits because -0 is not the same as 0 everywhere.
	auto toBits = [](float value) {
		return std::bit_cast<uint32_t>(value);
	};
	auto resting = toBits(ambientAirTemp);
	for (auto tile : count.OriginRect())
	{
		auto area = RectSized(tile * tileSize, Vec2{ tileSize, tileSize }) & sim.cells.OriginRect();
		uint32_t busy = 0;
		for (auto y = area.pos.Y; y < area.pos.Y + area.size.Y && !busy; y++)
		{
			auto *vx = &sim.vx[y][area.pos.X];
			auto *vy = &sim.vy[y][area.pos.X];
			auto *pv = &sim.pv[y][area.pos.X];
			auto *hv = &sim.hv[y][area.pos.X];
			auto *bmap = &sim.bmap[y][area.pos.X];
			for (auto x = 0; x < area.size.X; x++)
			{
				busy |= toBits(vx[x]) | toBits(vy[x]);
				busy |= heat ? toBits(hv[x]) ^ resting : toBits(pv[x]) | uint32_t(bmap[x] == WL_FAN);
			}
		}
		busyTiles[tile.Y][tile.X] = busy ? 1 : 0;
	}
	auto canSkip = sim.skipTiles && (heat ? restingTemp == ambientAirTemp : !(toBits(edgePressure) | toBits(edgeVelocityX) | toBits(edgeVelocityY)));
	activeTiles.Fill(canSkip ? 0 : 1);
	if (canSkip)
	{
		for (auto tile : count.OriginRect())
		{
			if (busyTiles[tile.Y][tile.X])
			{
				activeTiles.Fill(RectSized(tile - Vec2{ 1, 1 }, Vec2{ 3, 3 }) & count.OriginRect(), 1);
			}
		}
	}
}

template<class Func>
void Air::ForEachInactiveRow(Func func)
{
	for (auto y = 0; y < sim.ycells; y++)
	{
		for (auto x = 0; x < sim.xcells; x += tileSize)
		{
			if (!activeTiles[y / tileSize][x / tileSize])
			{
				func(y, x, std::min(x + tileSize, sim.xcells));
			}
		}
	}
}

// The sizes are template parameters because loops with constant bounds are faster, and because with
// -ffast-math the compiler rounds differently if they aren't, which would make standard size
// simulations diverge from those run by the official game. 0 stands for any other size.
template<int constantXCells, int constantYCells>
void Air::update_airh_impl()
{
	const int xcells = constantXCells ? constantXCells : sim.xcells;
	const int ycells = constantYCells ? constantYCells : sim.ycells;
	auto &vx = sim.vx;
	auto &vy = sim.vy;
	auto &hv = sim.hv;
	for (auto i=0; i<ycells; i++) //sets air temp on the edges every frame
	{
		hv[i][0] = ambientAirTemp;
		hv[i][1] = ambientAirTemp;
		hv[i][xcells-2] = ambientAirTemp;
		hv[i][xcells-1] = ambientAirTemp;
	}
	for (auto i=0; i<xcells; i++) //sets air temp on the edges every frame
	{
		hv[0][i] = ambientAirTemp;
		hv[1][i] = ambientAirTemp;
		hv[ycells-2][i] = ambientAirTemp;
		hv[ycells-1][i] = ambientAirTemp;
	}
	if constexpr (!constantXCells)
	{
		FindActiveTiles(true);
	}
	for (auto y=0; y<ycells; y++) //update air temp and velocity
	{
		for (auto x=0; x<xcells; x++)
		{
			if constexpr (!constantXCells)
			{
				if (SkipInactive(x, y))
				{
					continue;
				}
			}
			auto dh = 0.0f;
			auto dx = 0.0f;
			auto dy = 0.0f;
			for (auto j = -1; j <= 1; j++)
			{
				for (auto i = -1; i <= 1; i++)
				{
					if (y+j > 0 && y+j < ycells-1 && x+i > 0 && x+i < xcells-1 && !(bmap_blockairh[y+j][x+i]&0x8))
					{
						auto f = kernel[i+1+(j+1)*3];
						dh += hv[y+j][x+i]*f;
						dx += vx[y+j][x+i]*f;
						dy += vy[y+j][x+i]*f;
					}
					else
					{
						auto f = kernel[i+1+(j+1)*3];
						dh += hv[y][x]*f;
						dx += vx[y][x]*f;
						dy += vy[y][x]*f;
					}
				}
			}

			// Trying to take air temp from far away.
			// The code is almost identical to the "far away" velocity code from update_air
			auto tx = x - dx*advDistanceMult;
			auto ty = y - dy*advDistanceMult;
			if ((std::abs(dx*advDistanceMult)>1.0f || std::abs(dy*advDistanceMult)>1.0f) && (tx>=2 && tx<xcells-2 && ty>=2 && ty<ycells-2))
			{
				float stepX, stepY;
				int stepLimit;
				if (std::abs(dx)>std::abs(dy))
				{
					stepX = (dx<0.0f) ? 1.f : -1.f;
					stepY = -dy/fabsf(dx);
					stepLimit = (int)(fabsf(dx*advDistanceMult));
				}
				else
				{
					stepY = (dy<0.0f) ? 1.f : -1.f;
					stepX = -dx/fabsf(dy);
					stepLimit = (int)(fabsf(dy*advDistanceMult));
				}
				tx = float(x);
				ty = float(y);
				auto step = 0;
				for (; step<stepLimit; ++step)
				{
					tx += stepX;
					ty += stepY;
					if (!Vec2(xcells, ycells).OriginRect().Contains({ int(tx+0.5f), int(ty+0.5f) }) || bmap_blockairh[(int)(ty+0.5f)][(int)(tx+0.5f)]&0x8)
					{
						tx -= stepX;
						ty -= stepY;
						break;
					}
				}
				if (step==stepLimit)
				{
					// No wall found
					tx = x - dx*advDistanceMult;
					ty = y - dy*advDistanceMult;
				}
			}
			auto i = (int)tx;
			auto j = (int)ty;
			tx -= i;
			ty -= j;
			if (!(bmap_blockairh[y][x]&0x8) && i>=0 && i<xcells-1 && j>=0 && j<ycells-1 && tx >= 0.0f && ty >= 0.0f)
			{
				auto odh = dh;
				dh *= 1.0f - AIR_VADV;
				dh += AIR_VADV*(1.0f-tx)*(1.0f-ty)*((bmap_blockairh[j][i]&0x8) ? odh : hv[j][i]);
				dh += AIR_VADV*tx*(1.0f-ty)*((bmap_blockairh[j][i+1]&0x8) ? odh : hv[j][i+1]);
				dh += AIR_VADV*(1.0f-tx)*ty*((bmap_blockairh[j+1][i]&0x8) ? odh : hv[j+1][i]);
				dh += AIR_VADV*tx*ty*((bmap_blockairh[j+1][i+1]&0x8) ? odh : hv[j+1][i+1]);
			}

			// Don't update if the current cell blocks ambient heat
			if (bmap_blockairh[y][x]&0x8)
				dh = hv[y][x];

			// Temp caps
			if (dh > MAX_TEMP) dh = MAX_TEMP;
			if (dh < MIN_TEMP) dh = MIN_TEMP;

			ohv[y][x] = dh;

			// Air convection.
			float dvx, dvy;
			dvx = vx[y][x];
		       	dvy = vy[y][x];

			if (x>=2 && x<xcells-2 && y>=2 && y<ycells-2)
			{
				float convGravX, convGravY;
				sim.GetGravityField(x*CELL, y*CELL, -1.0f, -1.0f, convGravX, convGravY);

				switch (convectionMode)
				{
					case AIRC_LEGACY:
						{
							// Air convection pre 99.0
							auto weight = ((hv[y][x] - hv[y][x-1]) * convGravX + (hv[y][x] - hv[y-1][x]) * convGravY) / 5000.0f;
							if (weight > 0 && !(bmap_blockairh[y-1][x]&0x8))
							{
								dvx += weight * convGravX;
								dvy += weight * convGravY;
							}
						}
						break;
					case AIRC_BOUSSINESQ:
						{
							// Boussinesq approximation, i.e. we assume density to be nonconstant only
							// near the gravity term of the fluid equation, and we suppose that it depends linearly on the
							// difference between the current temperature (hv[y][x]) and some "stationary" temperature (ambientAirTemp).

							// Cap the gravity field
							float gravMagn = std::sqrt(convGravX*convGravX + convGravY*convGravY);
							if (gravMagn > 10.0f)
							{
								convGravX /= 0.1f*gravMagn;
								convGravY /= 0.1f*gravMagn;
							}

							auto weight = (hv[y][x] - ambientAirTemp) / 10000.0f;

							// Our approximation works best when the temperature difference is small, so we cap it from above.
							if (weight > 0.01f) weight = 0.01f;

							dvx += weight * convGravX;
							dvy += weight * convGravY;
						}
						break;
					default:
						break;
				}
			}

			// Velocity cap
			if (dvx > MAX_PRESSURE) dvx = MAX_PRESSURE;
			if (dvx < MIN_PRESSURE) dvx = MIN_PRESSURE;
			if (dvy > MAX_PRESSURE) dvy = MAX_PRESSURE;
			if (dvy < MIN_PRESSURE) dvy = MIN_PRESSURE;

			vx[y][x] = dvx;
			vy[y][x] = dvy;
		}
	}
	if constexpr (!constantXCells)
	{
		ForEachInactiveRow([this](int y, int first, int end) {
			std::fill(&ohv[y][first], &ohv[y][first] + (end - first), ambientAirTemp);
		});
		if (restingTemp != ambientAirTemp)
		{
			// Nothing was skipped. See whether that would have been right.
			auto stable = true;
			auto found = false;
			for (auto tile : busyTiles.Size().OriginRect())
			{
				auto busy = false;
				for (auto p : RectSized(tile - Vec2{ 1, 1 }, Vec2{ 3, 3 }) & busyTiles.Size().OriginRect())
				{
					busy = busy || busyTiles[p.Y][p.X];
				}
				if (busy)
				{
					continue;
				}
				found = true;
				for (auto p : RectSized(tile * tileSize, Vec2{ tileSize, tileSize }) & sim.cells.OriginRect())
				{
					stable = stable && ohv[p.Y][p.X] == ambientAirTemp && vx[p.Y][p.X] == 0.0f && vy[p.Y][p.X] == 0.0f;
				}
			}
			if (found && stable)
			{
				restingTemp = ambientAirTemp;
			}
		}
	}
	std::swap(hv, ohv);
}

static float Mix(float a, float b, float f)
{
	return a + (b - a) * f;
}

template<int constantXCells, int constantYCells>
void Air::update_air_impl()
{
	const int xcells = constantXCells ? constantXCells : sim.xcells;
	const int ycells = constantYCells ? constantYCells : sim.ycells;
	auto &vx = sim.vx;
	auto &vy = sim.vy;
	auto &pv = sim.pv;
	auto &fvx = sim.fvx;
	auto &fvy = sim.fvy;
	auto &bmap = sim.bmap;
	if (airMode != AIR_NOUPDATE) //airMode 4 is no air/pressure update
	{
		for (auto i=0; i<ycells; i++) //reduces pressure/velocity on the edges every frame
		{
			pv[i][       0] = Mix(edgePressure , pv[i][       0], 0.8f);
			pv[i][       1] = Mix(edgePressure , pv[i][       1], 0.8f);
			pv[i][xcells-2] = Mix(edgePressure , pv[i][xcells-2], 0.8f);
			pv[i][xcells-1] = Mix(edgePressure , pv[i][xcells-1], 0.8f);
			vx[i][       0] = Mix(edgeVelocityX, vx[i][       0], 0.9f);
			vx[i][       1] = Mix(edgeVelocityX, vx[i][       1], 0.9f);
			vx[i][xcells-2] = Mix(edgeVelocityX, vx[i][xcells-2], 0.9f);
			vx[i][xcells-1] = Mix(edgeVelocityX, vx[i][xcells-1], 0.9f);
			vy[i][       0] = Mix(edgeVelocityY, vy[i][       0], 0.9f);
			vy[i][       1] = Mix(edgeVelocityY, vy[i][       1], 0.9f);
			vy[i][xcells-2] = Mix(edgeVelocityY, vy[i][xcells-2], 0.9f);
			vy[i][xcells-1] = Mix(edgeVelocityY, vy[i][xcells-1], 0.9f);
		}
		for (auto i=0; i<xcells; i++) //reduces pressure/velocity on the edges every frame
		{
			pv[       0][i] = Mix(edgePressure , pv[       0][i], 0.8f);
			pv[       1][i] = Mix(edgePressure , pv[       1][i], 0.8f);
			pv[ycells-2][i] = Mix(edgePressure , pv[ycells-2][i], 0.8f);
			pv[ycells-1][i] = Mix(edgePressure , pv[ycells-1][i], 0.8f);
			vx[       0][i] = Mix(edgeVelocityX, vx[       0][i], 0.9f);
			vx[       1][i] = Mix(edgeVelocityX, vx[       1][i], 0.9f);
			vx[ycells-2][i] = Mix(edgeVelocityX, vx[ycells-2][i], 0.9f);
			vx[ycells-1][i] = Mix(edgeVelocityX, vx[ycells-1][i], 0.9f);
			vy[       0][i] = Mix(edgeVelocityY, vy[       0][i], 0.9f);
			vy[       1][i] = Mix(edgeVelocityY, vy[       1][i], 0.9f);
			vy[ycells-2][i] = Mix(edgeVelocityY, vy[ycells-2][i], 0.9f);
			vy[ycells-1][i] = Mix(edgeVelocityY, vy[ycells-1][i], 0.9f);
		}

		if constexpr (!constantXCells)
		{
			FindActiveTiles(false);
		}

		for (auto j=1; j<ycells-1; j++) //clear some velocities near walls
		{
			for (auto i=1; i<xcells-1; i++)
			{
				if constexpr (!constantXCells)
				{
					if (SkipInactive(i, j))
					{
						continue;
					}
				}
				if (bmap_blockair[j][i])
				{
					vx[j][i] = 0.0f;
					vx[j][i-1] = 0.0f;
					vx[j][i+1] = 0.0f;
					vy[j][i] = 0.0f;
					vy[j-1][i] = 0.0f;
					vy[j+1][i] = 0.0f;
				}
			}
		}

		for (auto y=1; y<ycells-1; y++) //pressure adjustments from velocity
		{
			for (auto x=1; x<xcells-1; x++)
			{
				if constexpr (!constantXCells)
				{
					if (SkipInactive(x, y))
					{
						continue;
					}
				}
				auto dp = 0.0f;
				dp += vx[y][x-1] - vx[y][x+1];
				dp += vy[y-1][x] - vy[y+1][x];
				pv[y][x] = Mix(edgePressure, pv[y][x], AIR_PLOSS);
				pv[y][x] += dp*AIR_TSTEPP * 0.5f;;
			}
		}

		for (auto y=1; y<ycells-1; y++) //velocity adjustments from pressure
		{
			for (auto x=1; x<xcells-1; x++)
			{
				if constexpr (!constantXCells)
				{
					if (SkipInactive(x, y))
					{
						continue;
					}
				}
				auto dx = 0.0f;
				auto dy = 0.0f;
				dx += pv[y][x-1] - pv[y][x+1];
				dy += pv[y-1][x] - pv[y+1][x];
				vx[y][x] = Mix(edgeVelocityX, vx[y][x], AIR_VLOSS);
				vy[y][x] = Mix(edgeVelocityY, vy[y][x], AIR_VLOSS);
				vx[y][x] += dx*AIR_TSTEPV * 0.5f;
				vy[y][x] += dy*AIR_TSTEPV * 0.5f;
				if (bmap_blockair[y][x-1] || bmap_blockair[y][x] || bmap_blockair[y][x+1])
					vx[y][x] = 0;
				if (bmap_blockair[y-1][x] || bmap_blockair[y][x] || bmap_blockair[y+1][x])
					vy[y][x] = 0;
			}
		}

		for (auto y=0; y<ycells; y++) //update velocity and pressure
		{
			for (auto x=0; x<xcells; x++)
			{
				if constexpr (!constantXCells)
				{
					if (SkipInactive(x, y))
					{
						continue;
					}
				}
				auto dx = 0.0f;
				auto dy = 0.0f;
				auto dp = 0.0f;
				for (auto j=-1; j<2; j++)
				{
					for (auto i=-1; i<2; i++)
					{
						if (y+j>0 && y+j<ycells-1 &&
						        x+i>0 && x+i<xcells-1 &&
						        !bmap_blockair[y+j][x+i])
						{
							auto f = kernel[i+1+(j+1)*3];
							dx += vx[y+j][x+i]*f;
							dy += vy[y+j][x+i]*f;
							dp += pv[y+j][x+i]*f;
						}
						else
						{
							auto f = kernel[i+1+(j+1)*3];
							dx += vx[y][x]*f;
							dy += vy[y][x]*f;
							dp += pv[y][x]*f;
						}
					}
				}

				auto tx = x - dx*advDistanceMult;
				auto ty = y - dy*advDistanceMult;
				if ((std::abs(dx*advDistanceMult)>1.0f || std::abs(dy*advDistanceMult)>1.0f) && (tx>=2 && tx<xcells-2 && ty>=2 && ty<ycells-2))
				{
					// Trying to take velocity from far away, check whether there is an intervening wall.
					// Step from current position to desired source location, looking for walls, with either the x or y step size being 1 cell
					float stepX, stepY;
					int stepLimit;
					if (std::abs(dx)>std::abs(dy))
					{
						stepX = (dx<0.0f) ? 1.f : -1.f;
						stepY = -dy/fabsf(dx);
						stepLimit = (int)(fabsf(dx*advDistanceMult));
					}
					else
					{
						stepY = (dy<0.0f) ? 1.f : -1.f;
						stepX = -dx/fabsf(dy);
						stepLimit = (int)(fabsf(dy*advDistanceMult));
					}
					tx = float(x);
					ty = float(y);
					auto step = 0;
					for (; step<stepLimit; ++step)
					{
						tx += stepX;
						ty += stepY;
						if (!Vec2(xcells, ycells).OriginRect().Contains({ int(tx+0.5f), int(ty+0.5f) }) || bmap_blockair[(int)(ty+0.5f)][(int)(tx+0.5f)])
						{
							tx -= stepX;
							ty -= stepY;
							break;
						}
					}
					if (step==stepLimit)
					{
						// No wall found
						tx = x - dx*advDistanceMult;
						ty = y - dy*advDistanceMult;
					}
				}
				auto i = (int)tx;
				auto j = (int)ty;
				tx -= i;
				ty -= j;
				if (!bmap_blockair[y][x] && i>=2 && i<xcells-3 && j>=2 && j<ycells-3 && tx >= 0.0f && ty >= 0.0f)
				{
					dx *= 1.0f - AIR_VADV;
					dy *= 1.0f - AIR_VADV;

					dx += AIR_VADV*(1.0f-tx)*(1.0f-ty)*vx[j][i];
					dy += AIR_VADV*(1.0f-tx)*(1.0f-ty)*vy[j][i];

					dx += AIR_VADV*tx*(1.0f-ty)*vx[j][i+1];
					dy += AIR_VADV*tx*(1.0f-ty)*vy[j][i+1];

					dx += AIR_VADV*(1.0f-tx)*ty*vx[j+1][i];
					dy += AIR_VADV*(1.0f-tx)*ty*vy[j+1][i];

					dx += AIR_VADV*tx*ty*vx[j+1][i+1];
					dy += AIR_VADV*tx*ty*vy[j+1][i+1];
				}

				//Vorticity confinement
				if (vorticityCoeff > 0.0f && x > 1 && x < xcells-2 && y > 1 && y < ycells-2)
				{
					auto dwx = (std::abs(vorticityBmap<constantXCells, constantYCells>(sim, y, x+1)) - std::abs(vorticityBmap<constantXCells, constantYCells>(sim, y, x-1)))*0.5f;
					auto dwy = (std::abs(vorticityBmap<constantXCells, constantYCells>(sim, y+1, x)) - std::abs(vorticityBmap<constantXCells, constantYCells>(sim, y-1, x)))*0.5f;
					auto norm = std::hypot(dwx, dwy);
					auto w = vorticityBmap<constantXCells, constantYCells>(sim, y, x);

					dx += vorticityCoeff/5.0f * dwy / (norm + 0.001f) * w;
					dy += vorticityCoeff/5.0f * (-dwx) / (norm + 0.001f) * w;
				}

				if (bmap[y][x] == WL_FAN)
				{
					dx += fvx[y][x];
					dy += fvy[y][x];
				}
				// pressure/velocity caps
				if (dp > MAX_PRESSURE) dp = MAX_PRESSURE;
				if (dp < MIN_PRESSURE) dp = MIN_PRESSURE;
				if (dx > MAX_PRESSURE) dx = MAX_PRESSURE;
				if (dx < MIN_PRESSURE) dx = MIN_PRESSURE;
				if (dy > MAX_PRESSURE) dy = MAX_PRESSURE;
				if (dy < MIN_PRESSURE) dy = MIN_PRESSURE;


				switch (airMode)
				{
				default:
				case AIR_ON:  //Default
					break;
				case AIR_PRESSUREOFF:  //0 Pressure
					dp = 0.0f;
					break;
				case AIR_VELOCITYOFF:  //0 Velocity
					dx = 0.0f;
					dy = 0.0f;
					break;
				case AIR_OFF: //0 Air
					dx = 0.0f;
					dy = 0.0f;
					dp = 0.0f;
					break;
				case AIR_NOUPDATE: //No Update
					break;
				}

				ovx[y][x] = dx;
				ovy[y][x] = dy;
				opv[y][x] = dp;
			}
		}
		if constexpr (!constantXCells)
		{
			ForEachInactiveRow([this](int y, int first, int end) {
				if (!emptyTiles[y / tileSize][first / tileSize])
				{
					std::fill(&ovx[y][first], &ovx[y][first] + (end - first), 0.0f);
					std::fill(&ovy[y][first], &ovy[y][first] + (end - first), 0.0f);
					std::fill(&opv[y][first], &opv[y][first] + (end - first), 0.0f);
				}
			});
			// These now get what was there before the update, which is nothing in tiles that aren't active.
			for (auto tile : emptyTiles.Size().OriginRect())
			{
				emptyTiles[tile.Y][tile.X] = !activeTiles[tile.Y][tile.X];
			}
		}
		std::swap(vx, ovx);
		std::swap(vy, ovy);
		std::swap(pv, opv);
	}
}

void Air::update_airh(void)
{
	if (sim.cells == CELLS)
	{
		update_airh_impl<XCELLS, YCELLS>();
	}
	else
	{
		update_airh_impl<0, 0>();
	}
}

void Air::update_air(void)
{
	if (sim.cells == CELLS)
	{
		update_air_impl<XCELLS, YCELLS>();
	}
	else
	{
		update_air_impl<0, 0>();
	}
}

void Air::Invert()
{
	auto &vx = sim.vx;
	auto &vy = sim.vy;
	auto &pv = sim.pv;
	for (auto nx = 0; nx<sim.xcells; nx++)
	{
		for (auto ny = 0; ny<sim.ycells; ny++)
		{
			pv[ny][nx] = -pv[ny][nx];
			vx[ny][nx] = -vx[ny][nx];
			vy[ny][nx] = -vy[ny][nx];
		}
	}
}

// called when loading saves / stamps to ensure nothing "leaks" the first frame
void Air::ApproximateBlockAirMaps(Rect<int> targetBlocks)
{
	for (auto [ x, y ] : targetBlocks)
	{
		bmap_blockair[y][x] = (sim.bmap[y][x]==WL_WALL || sim.bmap[y][x]==WL_WALLELEC || sim.bmap[y][x]==WL_BLOCKAIR || (sim.bmap[y][x]==WL_EWALL && !sim.emap[y][x]));
		bmap_blockairh[y][x] = (bmap_blockair[y][x] || sim.bmap[y][x]==WL_GRAV) ? 0x8 : 0;
	}

	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;
	for (int i = 0; i < sim.parts.active; i++)
	{
		int type = sim.parts[i].type;
		if (!type)
			continue;
		// Real TTAN would only block if there was enough TTAN
		// but it would be more expensive and complicated to actually check that
		// so just block for a frame, if it wasn't supposed to block it will continue allowing air next frame
		if (type == PT_TTAN || type == PT_RSSS)
		{
			int x = ((int)(sim.parts[i].x+0.5f))/CELL, y = ((int)(sim.parts[i].y+0.5f))/CELL;
			if (targetBlocks.Contains({ x, y }))
			{
				bmap_blockair[y][x] = 1;
				bmap_blockairh[y][x] = 0x8;
			}
		}
		// mostly accurate insulator blocking, besides checking GEL
		else if (sd.IsHeatInsulator(sim.parts[i]) || elements[type].HeatConduct <= (sim.rng()%250))
		{
			int x = ((int)(sim.parts[i].x+0.5f))/CELL, y = ((int)(sim.parts[i].y+0.5f))/CELL;
			if (targetBlocks.Contains({ x, y }) && !(bmap_blockairh[y][x]&0x8))
				bmap_blockairh[y][x]++;
		}
	}
}

Air::Air(Simulation & simulation):
	sim(simulation),
	airMode(AIR_ON),
	ambientAirTemp(R_TEMP + 273.15f),
	edgePressure(0),
	edgeVelocityX(0),
	edgeVelocityY(0),
	vorticityCoeff(0.1f),
	convectionMode(AIRC_BOUSSINESQ)
{
	//Simulation should do this.
	make_kernel();
}

void Air::BeginParticles()
{
	collectEffects = sim.physicsFixes;
	if (!collectEffects)
	{
		return;
	}
	frameVx = sim.vx;
	frameVy = sim.vy;
	if (effects.Size() != sim.cells)
	{
		effects = Map2D<ParticleEffect>(sim.cells);
	}
	effects.Fill(ParticleEffect{});
}

void Air::EndParticles()
{
	if (!collectEffects)
	{
		return;
	}
	collectEffects = false;
	for (auto p : sim.cells.OriginRect())
	{
		auto &effect = effects[p.Y][p.X];
		if (!effect.count)
		{
			continue;
		}
		// One after the other, the drag of each particle would be reduced by the loss of all later ones.
		// Reduce all of them by the average of that.
		auto dragFactor = 1.0f;
		if (auto lossEach = std::pow(effect.loss, 1.0f / effect.count); lossEach < 0.9999f)
		{
			dragFactor = (1.0f - effect.loss) / (effect.count * (1.0f - lossEach));
		}
		sim.vx[p.Y][p.X] = sim.vx[p.Y][p.X] * effect.loss + effect.dragX * dragFactor;
		sim.vy[p.Y][p.X] = sim.vy[p.Y][p.X] * effect.loss + effect.dragY * dragFactor;
	}
}
