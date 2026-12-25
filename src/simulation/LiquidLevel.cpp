#include "Simulation.h"
#include "ElementClasses.h"
#include "SimulationData.h"
#include <algorithm>
#include <cmath>
#include <tuple>

// Makes the surface of calm liquid level, also between tanks that are connected. Replaces flood_water with
// physicsFixes. That one looks through all connected liquid again for each particle that it tries to move,
// this does it once per frame for all of them.
void Simulation::LevelLiquids()
{
	if (gravityMode != GRAV_VERTICAL || grav)
	{
		return; // there is no such thing as a level surface
	}

	// What falls or splashes is not part of any body of liquid, or a tank would empty itself through a
	// waterfall at once. Particles that get in each other's way fall slowly too, so what is below has to be
	// calm as well, down to something solid.
	constexpr auto calmSpeed = 0.5f;
	auto &elements = SimulationData::CRef().elements;
	auto area = RectSized(Vec2{ CELL, CELL }, res - Vec2{ 2 * CELL, 2 * CELL }); // particles are destroyed outside of it
	calmLiquid.Start(res);
	flooded.Start(res);
	calmPixels.clear();
	for (int i = 0; i < parts.active; i++)
	{
		auto &part = parts[i];
		if (!part.type || elements[part.type].Falldown != 2 || std::abs(part.vx) > calmSpeed || std::abs(part.vy) > calmSpeed)
		{
			continue;
		}
		auto p = Vec2{ int(part.x + 0.5f), int(part.y + 0.5f) };
		if (area.Contains(p) && ID(pmap[p.Y][p.X]) == i)
		{
			calmLiquid.Add(p.X, p.Y);
			calmPixels.push_back(p);
		}
	}

	restingLiquid.Start(res);
	for (auto p : calmPixels)
	{
		auto below = Vec2{ p.X, p.Y + 1 };
		auto r = pmap[p.Y][p.X];
		auto isSupported = area.Contains(below)
			? !calmLiquid.Contains(below.X, below.Y) && elements[TYP(pmap[below.Y][below.X])].Falldown != 2 && !eval_move(TYP(r), below.X, below.Y, nullptr)
			: edgeMode == EDGE_SOLID;
		for (auto y = p.Y; isSupported && calmLiquid.Contains(p.X, y); y--)
		{
			restingLiquid.Add(p.X, y);
		}
	}

	for (auto start : calmPixels)
	{
		if (!restingLiquid.Contains(start.X, start.Y) || flooded.Contains(start.X, start.Y))
		{
			continue;
		}
		auto type = TYP(pmap[start.Y][start.X]);
		auto belongs = [this, type](int x, int y) {
			return restingLiquid.Contains(x, y) && !flooded.Contains(x, y) && TYP(pmap[y][x]) == type;
		};
		liquidSurface.clear();
		toFlood.assign(1, start);
		while (!toFlood.empty())
		{
			auto p = toFlood.back();
			toFlood.pop_back();
			if (!belongs(p.X, p.Y))
			{
				continue;
			}
			auto first = p.X;
			auto last = p.X;
			while (belongs(first - 1, p.Y))
			{
				first--;
			}
			while (belongs(last + 1, p.Y))
			{
				last++;
			}
			for (auto x = first; x <= last; x++)
			{
				flooded.Add(x, p.Y);
				if (!pmap[p.Y - 1][x])
				{
					liquidSurface.push_back({ x, p.Y });
				}
			}
			for (auto y : { p.Y - 1, p.Y + 1 })
			{
				for (auto x = first; x <= last; x++)
				{
					if (belongs(x, y) && (x == first || !belongs(x - 1, y)))
					{
						toFlood.push_back({ x, y });
					}
				}
			}
		}
		if (liquidSurface.size() < 2)
		{
			continue;
		}

		// Move the highest pixels of the surface on top of the lowest ones. In random order within a row,
		// otherwise it would all go to one side.
		for (auto n = liquidSurface.size() - 1; n > 0; n--)
		{
			std::swap(liquidSurface[n], liquidSurface[rng.between(0, int(n))]);
		}
		std::stable_sort(liquidSurface.begin(), liquidSurface.end(), [](auto one, auto other) {
			return one.Y < other.Y;
		});
		auto moves = liquidSurface.size() / 8 + 1;
		auto lowest = liquidSurface.size() - 1;
		for (size_t highest = 0; highest < lowest && moves; highest++)
		{
			auto from = liquidSurface[highest];
			auto r = pmap[from.Y][from.X];
			auto moved = false;
			while (highest < lowest && !moved)
			{
				auto to = liquidSurface[lowest] - Vec2{ 0, 1 };
				if (to.Y <= from.Y)
				{
					moves = 1; // level
					break;
				}
				lowest--;
				moved = area.Contains(to) && !pmap[to.Y][to.X] && eval_move(type, to.X, to.Y, nullptr) && move(ID(r), from.X, from.Y, float(to.X), float(to.Y));
			}
			moves--;
		}
	}
}
