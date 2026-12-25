#include "Simulation.h"
#include "Air.h"
#include "ElementClasses.h"
#include "gravity/Gravity.h"
#include <algorithm>
#include <cassert>
#include <functional>
#include <unordered_map>

template<class Func>
void Simulation::ForEachCellMap(Func func)
{
	constexpr auto zero = static_cast<unsigned char>(0);
	func(pv, air->edgePressure);
	func(vx, air->edgeVelocityX);
	func(vy, air->edgeVelocityY);
	func(hv, air->ambientAirTemp);
	func(bmap, zero);
	func(emap, zero);
	func(fvx, 0.f);
	func(fvy, 0.f);
	func(air->bmap_blockair, zero);
	func(air->bmap_blockairh, zero);
	// These have to be of the same size because they trade places with the ones above.
	func(air->opv, 0.f);
	func(air->ovx, 0.f);
	func(air->ovy, 0.f);
	func(air->ohv, 0.f);
}

// Changes the size of all maps and moves what is in them by shift. What was not there before is empty.
void Simulation::ResizeMaps(Vec2<int> newCells, Vec2<int> shift)
{
	auto kept = cells.OriginRect() & RectSized(-shift, newCells); // in old coordinates
	auto keptNow = RectSized(kept.pos + shift, kept.size);
	auto toRes = [](Rect<int> area) {
		return RectSized(area.pos * CELL, area.size * CELL);
	};
	auto keptRes = toRes(kept);
	auto shiftRes = shift * CELL;
	auto newRes = newCells * CELL;

	auto movePlane = [&](auto &plane, auto background) {
		auto moved = GravityPlane<decltype(background)>(newCells, background);
		for (int y = kept.pos.Y; y < kept.pos.Y + kept.size.Y; y++)
		{
			std::copy_n(plane.RowIterator({ kept.pos.X, y }), kept.size.X, moved.RowIterator({ kept.pos.X + shift.X, y + shift.Y }));
		}
		return moved;
	};
	// Everything that needs memory comes first, so that there is nothing to undo if there is not enough.
	auto newGravIn = gravIn;
	newGravIn.mass = movePlane(gravIn.mass, 0.f);
	newGravIn.mask = movePlane(gravIn.mask, UINT32_C(0xFFFFFFFF));
	auto newGravOut = gravOut;
	newGravOut.forceX = movePlane(gravOut.forceX, 0.f);
	newGravOut.forceY = movePlane(gravOut.forceY, 0.f);
	auto newLimit = int(std::min(int64_t(newRes.X) * newRes.Y, int64_t(Parts::maxLimit)));
	std::vector<int> newTempParts(std::max(newRes.X, newRes.Y));
	auto newLolz = Map2D<int>({ newRes.Y / 9, newRes.X / 9 });
	auto newLove = Map2D<int>({ newRes.Y / 9, newRes.X / 9 });
	std::vector<std::function<void ()>> replace;
	auto newTiles = Map2D<unsigned char>(TileCount(newRes));
	auto tileShift = shiftRes / tileSize;
	if (tileShift * tileSize == shiftRes && vx.CanGrow(newCells, shift) && pmap.CanGrow(newRes, shiftRes))
	{
		newTiles.CopyFrom(usedTiles, usedTiles.Size().OriginRect(), tileShift);
	}
	else
	{
		auto reallocate = [&](Vec2<int> spare) {
			replace.clear();
			ForEachCellMap([&](auto &map, auto background) {
				auto moved = std::make_shared<std::remove_reference_t<decltype(map)>>(newCells, spare);
				moved->CopyFrom(map, kept, shift);
				moved->FillAround(keptNow, background);
				replace.push_back([&map, moved]() {
					map = std::move(*moved);
				});
			});
			auto reallocatePixels = [&](auto &map) {
				auto moved = std::make_shared<std::remove_reference_t<decltype(map)>>(newRes, spare * CELL);
				for (int row = 0; row < usedTiles.Size().Y; row++)
				{
					ForEachTileRun(usedTiles, row, [&](int first, int last) {
						auto used = RectSized(Vec2{ first, row }, Vec2{ last - first, 1 });
						moved->CopyFrom(map, RectSized(used.pos * tileSize, used.size * tileSize) & keptRes, shiftRes);
					});
				}
				replace.push_back([&map, moved]() {
					map = std::move(*moved);
				});
			};
			for (auto tile : usedTiles.Size().OriginRect())
			{
				auto used = RectSized(tile * tileSize, Vec2{ tileSize, tileSize }) & keptRes;
				if (usedTiles[tile.Y][tile.X] && used)
				{
					auto first = (used.pos + shiftRes) / tileSize;
					auto last = (used.pos + used.size - Vec2{ 1, 1 } + shiftRes) / tileSize;
					newTiles.Fill(RectBetween(first, last), 1);
				}
			}
			reallocatePixels(pmap);
			reallocatePixels(photons);
			reallocatePixels(pmap_count);
		};
		auto grows = kept == cells.OriginRect();
		try
		{
			// Growing often happens again and again, have room for that. It costs nothing until it is used.
			auto spare = grows && kept ? newCells / 2 : Vec2{ 0, 0 };
			spare.X += spare.X % 16 ? 0 : 1; // rows that are a power of two apart compete for the same cache lines
			reallocate(grows && kept ? spare : Vec2{ 0, 0 });
		}
		catch (const std::bad_alloc &)
		{
			reallocate({ 0, 0 });
		}
	}
	parts.Reserve(newLimit);

	if (replace.empty())
	{
		ForEachCellMap([&](auto &map, auto background) {
			map.Grow(newCells, shift);
			map.FillAround(keptNow, background);
		});
		pmap.Grow(newRes, shiftRes);
		photons.Grow(newRes, shiftRes);
		pmap_count.Grow(newRes, shiftRes);
	}
	for (auto &func : replace)
	{
		func();
	}
	if (!skipTiles)
	{
		newTiles.Fill(1);
	}
	usedTiles = std::move(newTiles);
	air->WorldResized();
	gol = {};
	Element_LOLZ_lolz = std::move(newLolz);
	Element_LOVE_love = std::move(newLove);
	Element_PSTN_tempParts = std::move(newTempParts);

	cells = newCells;
	res = newRes;
	xcells = cells.X;
	ycells = cells.Y;
	xres = res.X;
	yres = res.Y;
	parts.limit = newLimit;

	auto gravityEnabled = bool(grav);
	grav.reset();
	gravIn = std::move(newGravIn);
	gravOut = std::move(newGravOut);
	gravWallChanged = true;
	gravForceRecalc = true;
	if (gravityEnabled)
	{
		grav = Gravity::Create(cells);
	}
}

void Simulation::SetWorldSize(Vec2<int> newCells)
{
	assert(ValidWorldSize(newCells));
	if (cells == newCells)
	{
		return;
	}
	clear_sim(); // resets things that depend on the current size
	ResizeMaps(newCells, { 0, 0 });
	clear_sim();
}

void Simulation::ResizeWorld(Vec2<int> newCells, Vec2<int> shift)
{
	assert(ValidWorldSize(newCells));
	auto kept = cells.OriginRect() & RectSized(-shift, newCells); // in old coordinates
	auto keptRes = RectSized(kept.pos * CELL, kept.size * CELL);
	auto shrinks = kept != cells.OriginRect();
	ResizeMaps(newCells, shift);

	auto shiftRes = shift * CELL;
	auto shiftFloat = Vec2<float>(float(shiftRes.X), float(shiftRes.Y));
	for (int i = 0; i < parts.active; i++)
	{
		auto &part = parts[i];
		if (!part.type)
		{
			continue;
		}
		auto pos = Vec2{ int(part.x + 0.5f), int(part.y + 0.5f) };
		part.x += shiftFloat.X;
		part.y += shiftFloat.Y;
		if (shrinks && !keptRes.Contains(pos))
		{
			kill_part(i);
		}
	}
	auto moveStickman = [shiftFloat](playerst &stickman) {
		for (int i = 0; i < 4; i++)
		{
			stickman.legs[i] += shiftFloat;
			stickman.legsp[i] += shiftFloat;
		}
	};
	moveStickman(player);
	moveStickman(player2);
	std::for_each(std::begin(fighters), std::end(fighters), moveStickman);
	signs.erase(std::remove_if(signs.begin(), signs.end(), [keptRes](auto &sign) {
		return !keptRes.Contains({ sign.x, sign.y });
	}), signs.end());
	for (auto &sign : signs)
	{
		sign.x += shiftRes.X;
		sign.y += shiftRes.Y;
	}

	// A smaller world has fewer particle IDs. Only particles whose ID is too big get a new one, the
	// order of the others matters.
	if (parts.active > parts.limit)
	{
		std::unordered_map<int, int> newIDs;
		int to = 0;
		for (auto from = parts.limit; from < parts.active; from++)
		{
			if (!parts[from].type)
			{
				continue;
			}
			while (to < parts.limit && parts[to].type)
			{
				to++;
			}
			if (to < parts.limit)
			{
				parts[to] = parts[from];
				newIDs[from] = to;
			}
			parts[from].type = PT_NONE;
		}
		parts.active = parts.limit;
		for (int i = 0; i < parts.active; i++)
		{
			auto &part = parts[i];
			if (part.type == PT_SOAP) // these refer to their neighbours
			{
				if (auto it = newIDs.find(part.tmp); (part.ctype & 2) && it != newIDs.end())
				{
					part.tmp = it->second;
				}
				if (auto it = newIDs.find(part.tmp2); (part.ctype & 4) && it != newIDs.end())
				{
					part.tmp2 = it->second;
				}
			}
		}
	}
	origin += shift;
	elementRecount = true;
	if (shrinks)
	{
		RecalcFreeParticles(false);
	}
}

void Simulation::ClearParticleMaps()
{
	for (int row = 0; row < usedTiles.Size().Y; row++)
	{
		ForEachTileRun(usedTiles, row, [this, row](int first, int last) {
			auto area = RectSized(Vec2{ first, row } * tileSize, Vec2{ last - first, 1 } * tileSize);
			pmap.Fill(area, 0);
			pmap_count.Fill(area, 0);
			photons.Fill(area, 0);
		});
	}
	usedTiles.Fill(skipTiles ? 0 : 1);
}

void RenderableSimulation::CopyFrom(const RenderableSimulation &other, std::optional<Rect<int>> visible)
{
	RenderableSimulationState::operator =(other);

	// Streamlines go anywhere, and the range of temperatures is that of all air.
	auto needsEverything = !visible || aheat_enable;
	for (int y = 0; y < ycells && !needsEverything; y++)
	{
		needsEverything = std::find(&other.bmap[y][0], &other.bmap[y][0] + xcells, WL_STREAM) != &other.bmap[y][0] + xcells;
	}
	if (needsEverything || bmap.Size() != other.bmap.Size())
	{
		CellMaps::operator =(other);
	}
	else
	{
		constexpr auto margin = 8; // in cells
		auto area = RectBetween(visible->pos / CELL, (visible->pos + visible->size) / CELL).Inset(-margin) & cells.OriginRect();
		for (auto map : { &CellMaps::vx, &CellMaps::vy, &CellMaps::pv, &CellMaps::hv })
		{
			(this->*map).CopyFrom(other.*map, area);
		}
		bmap.CopyFrom(other.bmap, area);
		emap.CopyFrom(other.emap, area);
		auto copyPlane = [area](auto &to, const auto &from) {
			for (int y = area.pos.Y; y < area.pos.Y + area.size.Y; y++)
			{
				std::copy_n(from.RowIterator({ area.pos.X, y }), area.size.X, to.RowIterator({ area.pos.X, y }));
			}
		};
		copyPlane(gravIn.mask, other.gravIn.mask);
		copyPlane(gravOut.forceX, other.gravOut.forceX);
		copyPlane(gravOut.forceY, other.gravOut.forceY);
	}

	if (pmap.Size() != other.pmap.Size())
	{
		pmap = Map2D<int>(other.pmap.Size());
		photons = Map2D<int>(other.pmap.Size());
		usedTiles = Map2D<unsigned char>(other.usedTiles.Size());
	}
	auto tiles = usedTiles.Size().OriginRect();
	if (visible)
	{
		constexpr auto margin = 1; // in tiles
		tiles &= RectBetween(visible->pos / tileSize, (visible->pos + visible->size) / tileSize).Inset(-margin);
	}
	for (auto tile : tiles)
	{
		// What is only used here is copied too, this clears it.
		if (usedTiles[tile.Y][tile.X] || other.usedTiles[tile.Y][tile.X])
		{
			auto area = RectSized(tile * tileSize, Vec2{ tileSize, tileSize }) & res.OriginRect();
			pmap.CopyFrom(other.pmap, area);
			photons.CopyFrom(other.photons, area);
			usedTiles[tile.Y][tile.X] = other.usedTiles[tile.Y][tile.X];
		}
	}
}
