#include "MoveTool.h"
#include "gui/game/Brush.h"
#include "simulation/ElementClasses.h"
#include "simulation/ElementDefs.h"
#include "simulation/Simulation.h"
#include "simulation/SimulationData.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

// Held ones that are further than this from where they were left are not the same anymore.
constexpr auto maxDrift = 20;

static Vec2<int> PartPosition(const Particle &part)
{
	return { int(part.x + 0.5f), int(part.y + 0.5f) };
}

static bool CanGrab(int type)
{
	return type > 0 && type < PT_NUM && (SimulationData::CRef().elements[type].Properties & (TYPE_PART | TYPE_LIQUID));
}

void MoveTool::Click(Simulation *sim, Brush const &brush, ui::Point position)
{
	grabbed.clear();
}

void MoveTool::Draw(Simulation *sim, Brush const &brush, ui::Point position)
{
	grabbed.clear();
	auto radius = brush.GetRadius();
	auto area = RectBetween(-radius, radius);
	for (int i = 0; i < sim->parts.active; i++)
	{
		if (!CanGrab(sim->parts[i].type))
		{
			continue;
		}
		auto partPosition = PartPosition(sim->parts[i]);
		auto offset = partPosition - position;
		if (area.Contains(offset) && brush.bitmap[offset + radius])
		{
			grabbed.push_back({ i, offset, partPosition });
		}
	}
}

void MoveTool::DrawLine(Simulation *sim, Brush const &brush, ui::Point position1, ui::Point position2, bool dragging)
{
	if (dragging)
	{
		MoveTo(sim, position2);
	}
}

void MoveTool::MoveTo(Simulation *sim, ui::Point position)
{
	// Some may be gone or have become something else since the last time, or their place in the list
	// may have been given to something else.
	std::erase_if(grabbed, [sim](auto &item) {
		auto &part = sim->parts[item.id];
		auto drift = PartPosition(part) - item.position;
		return !CanGrab(part.type) || std::abs(drift.X) > maxDrift || std::abs(drift.Y) > maxDrift;
	});
	if (grabbed.empty())
	{
		return;
	}

	// Those in front go first, to make room for the others.
	Vec2<int> direction{ 0, 0 };
	for (auto &item : grabbed)
	{
		auto way = position + item.offset - PartPosition(sim->parts[item.id]);
		direction.X += (way.X > 0) - (way.X < 0);
		direction.Y += (way.Y > 0) - (way.Y < 0);
	}
	std::stable_sort(grabbed.begin(), grabbed.end(), [direction](auto &a, auto &b) {
		auto along = [direction](auto &item) {
			return int64_t(item.offset.X) * direction.X + int64_t(item.offset.Y) * direction.Y;
		};
		return along(a) > along(b);
	});

	std::vector<bool> held(sim->parts.active);
	for (auto &item : grabbed)
	{
		held[item.id] = true;
	}
	auto inside = RectBetween(Vec2{ CELL, CELL }, Vec2{ sim->xres - CELL - 1, sim->yres - CELL - 1 });
	for (auto &item : grabbed)
	{
		auto &part = sim->parts[item.id];
		auto current = PartPosition(part);
		auto target = (position + item.offset).Clamp(inside);
		auto tryMove = [&](Vec2<int> next) {
			if (next == current || !part.type)
			{
				return false;
			}
			auto there = sim->pmap[next.Y][next.X];
			if (there && held[ID(there)])
			{
				return false;
			}
			if (there && CanGrab(TYP(there)))
			{
				// Trade places with what is loose. On their own, not even water gets through water.
				auto &other = sim->parts[ID(there)];
				if (sim->IsWallBlocking(next.X, next.Y, part.type) || sim->IsWallBlocking(current.X, current.Y, other.type))
				{
					return false;
				}
				other.x = float(current.X);
				other.y = float(current.Y);
				part.x = float(next.X);
				part.y = float(next.Y);
				sim->pmap[current.Y][current.X] = there;
				sim->pmap[next.Y][next.X] = PMAP(item.id, part.type);
				current = next;
				return true;
			}
			if (sim->do_move(item.id, current.X, current.Y, float(next.X), float(next.Y)) <= 0)
			{
				return false;
			}
			current = next;
			return true;
		};
		// Pixel by pixel, so that walls and solids stop them.
		while (current != target)
		{
			auto way = target - current;
			auto length = float(std::max(std::abs(way.X), std::abs(way.Y)));
			auto next = current + Vec2{ int(std::lround(way.X / length)), int(std::lround(way.Y / length)) };
			// If something is in the way, slide along it.
			if (!tryMove(next) && !tryMove({ next.X, current.Y }) && !tryMove({ current.X, next.Y }))
			{
				break;
			}
		}
		if (part.type)
		{
			part.vx = 0;
			part.vy = 0;
			item.position = PartPosition(part);
		}
	}
}
