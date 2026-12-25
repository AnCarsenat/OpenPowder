#pragma once
#include "Particle.h"
#include "Stickman.h"
#include "WallType.h"
#include "Sign.h"
#include "ElementDefs.h"
#include "BuiltinGOL.h"
#include "MenuSection.h"
#include "AccessProperty.h"
#include "CoordStack.h"
#include "common/Map2D.h"
#include "common/tpt-rand.h"
#include "common/VisitedMap.h"
#include "gravity/Gravity.h"
#include "graphics/RendererFrame.h"
#include "Element.h"
#include "SimulationConfig.h"
#include "SimulationSettings.h"
#include <cstring>
#include <cstddef>
#include <span>
#include <vector>
#include <array>
#include <memory>
#include <optional>

constexpr int CHANNELS = int(MAX_TEMP - 73) / 100 + 2;

class FrameTime;
class Snapshot;
class Brush;
struct SimulationSample;
struct matrix2d;
struct vector2d;

class Simulation;
class Renderer;
class Air;
class GameSave;

class Parts
{
	struct Deleter
	{
		void operator ()(Particle *ptr) const
		{
			std::free(ptr);
		}
	};
	std::unique_ptr<Particle, Deleter> memory;
	Particle *data = nullptr;
	int capacity = 0;
	int used = 0; // everything from this one on has never been written to
	int pfree;

public:
	// The particle maps have no space for bigger IDs.
	static constexpr int maxLimit = 1 << (31 - PMAPBITS);

	// initialized in clear_sim
	int active = 0;
	// how many particles there can be, depends on the size of the simulation
	int limit = 0;

	operator const Particle *() const
	{
		return data;
	}

	operator Particle *()
	{
		return data;
	}

	Parts()
	{
		Reserve(NPART);
		limit = NPART;
		Reset();
	}

	Parts(const Parts &other) = delete;

	Parts &operator =(const Parts &other)
	{
		Reserve(other.limit);
		std::copy_n(other.data, other.active, data);
		used = std::max(used, other.active);
		active = other.active;
		limit = other.limit;
		pfree = other.pfree;
		return *this;
	}

	Parts(const Parts &&other) = delete;
	Parts &operator =(const Parts &&other) = delete;

	void Reserve(int newCapacity); // invalidates pointers to particles
	void Reset();
	void Free(int i);
	int Alloc();
	void Flatten();

	bool MaxPartsReached() const
	{
		return pfree == -1 && active >= limit;
	}
};

struct RenderableSimulationState
{
	// The size of the simulation and of the maps below. Change with SetWorldSize or ResizeWorld.
	Vec2<int> cells = CELLS;
	Vec2<int> res = RES;
	int xcells = XCELLS;
	int ycells = YCELLS;
	int xres = XRES;
	int yres = YRES;
	// How many cells ResizeWorld has added on the left and on the top since the simulation was cleared.
	Vec2<int> origin = { 0, 0 };

	bool InBounds(int x, int y) const
	{
		return x >= 0 && y >= 0 && x < xres && y < yres;
	}

	bool InCellBounds(int x, int y) const
	{
		return x >= 0 && y >= 0 && x < xcells && y < ycells;
	}

	bool gravForceRecalc = true;
	std::vector<sign> signs;

	int currentTick = 0;
	int emp_decor = 0;

	playerst player;
	playerst player2;
	fighterst fighters[MAX_FIGHTERS]; //Defined in Stickman.h

	Parts parts;

	int aheat_enable = 0;
	int edgeMode = EDGE_VOID;

	bool useLuaCallbacks = false;
};

struct CellMaps
{
	GravityInput gravIn{ CELLS };
	GravityOutput gravOut{ CELLS }; // invariant: when grav is empty, this is in its default-constructed state

	Map2D<float> vx{ CELLS };
	Map2D<float> vy{ CELLS };
	Map2D<float> pv{ CELLS };
	Map2D<float> hv{ CELLS };

	Map2D<unsigned char> bmap{ CELLS };
	Map2D<unsigned char> emap{ CELLS };
};

struct RenderableSimulation : public RenderableSimulationState, public CellMaps
{
	Map2D<int> pmap{ RES };
	Map2D<int> photons{ RES };

	// The maps above are cleared and copied in every frame. Most of a big world is empty, so this is only
	// done for tiles that have been used: outside of them, everything is zero. Whatever puts a particle
	// into the maps has to call MarkUsed.
	static constexpr int tileSize = 64; // in particles
	Map2D<unsigned char> usedTiles{ TileCount(RES) };
	bool skipTiles = true; // only makes a difference for speed

	static constexpr Vec2<int> TileCount(Vec2<int> size)
	{
		return { (size.X + tileSize - 1) / tileSize, (size.Y + tileSize - 1) / tileSize };
	}

	void MarkUsed(int x, int y)
	{
		usedTiles[y / tileSize][x / tileSize] = 1;
	}

	// Calls func(first, last + 1) for all groups of tiles next to each other in a row that are marked in tiles.
	template<class Func>
	static void ForEachTileRun(const Map2D<unsigned char> &tiles, int row, Func func)
	{
		auto count = tiles.Size().X;
		for (int first = 0; first < count; first++)
		{
			if (tiles[row][first])
			{
				auto last = first;
				while (last < count && tiles[row][last])
				{
					last++;
				}
				func(first, last);
				first = last;
			}
		}
	}

	// For loops over everything, row by row: if there is nothing in the tile that (x, y) is in, returns true
	// and moves x to the end of the tile.
	bool SkipUnused(int &x, int y) const
	{
		if (usedTiles[y / tileSize][x / tileSize])
		{
			return false;
		}
		x |= tileSize - 1;
		return true;
	}

	RenderableSimulation() = default;
	RenderableSimulation(const RenderableSimulation &) = delete;
	RenderableSimulation &operator =(const RenderableSimulation &) = delete;

	// Copies what is needed to draw visible, which is in particles, or everything if it is empty. The maps
	// have older contents everywhere else.
	void CopyFrom(const RenderableSimulation &other, std::optional<Rect<int>> visible);
};

class Simulation : public RenderableSimulation
{
public:
	GravityPtr grav;
	std::unique_ptr<Air> air;

	RNG rng;

	int replaceModeSelected = 0;
	int replaceModeFlags = 0;
	int debug_nextToUpdate = 0;
	int debug_mostRecentlyUpdated = -1; // -1 when between full update loops
	int elementCount[PT_NUM];
	int ISWIRE = 0;
	bool force_stacking_check = false;
	int emp_trigger_count = 0;
	bool etrd_count_valid = false;
	int etrd_life0_count = 0;
	int lightningRecreate = 0;
	bool gravWallChanged = false;

	Particle portalp[CHANNELS][8][80];
	int wireless[CHANNELS][2];

	int CGOL = 0;
	int GSPEED = 1;
	Map2D<std::array<unsigned int, 5>> gol; // all zero except in SimulateGoL, empty until it is needed

	Map2D<float> fvx{ CELLS };
	Map2D<float> fvy{ CELLS };
	Map2D<int> Element_LOLZ_lolz{ { YRES/9, XRES/9 } }; // x and y are the other way round
	Map2D<int> Element_LOVE_love{ { YRES/9, XRES/9 } };
	std::vector<int> Element_PSTN_tempParts;
	int Element_PPIP_ppip_changed;

	Map2D<unsigned int> pmap_count{ RES };

	int gravityMode = GRAV_VERTICAL;
	float customGravityX = 0;
	float customGravityY = 0;
	int legacy_enable = 0;
	int water_equal_test = 0;
	bool physicsFixes = false; // off means exactly like the official game
	int pretty_powder = 0;
	int sandcolour_frame = 0;
	int deco_space = DECOSPACE_SRGB;

	// initialized in clear_sim
	bool elementRecount;
	unsigned char fighcount; //Contains the number of fighters
	uint64_t frameCount;
	bool ensureDeterminism;

	// initialized very late >_>
	int NUM_PARTS;
	int sandcolour = 0;
	int sandcolour_interface = 0;

	void Load(const GameSave *save, bool includePressure, Vec2<int> blockP); // block coordinates
	std::unique_ptr<GameSave> Save(bool includePressure, Rect<int> partR); // particle coordinates
	void SaveSimOptions(GameSave &gameSave);
	SimulationSample GetSample(int x, int y);

	std::unique_ptr<Snapshot> CreateSnapshot() const;
	void Restore(const Snapshot &snap);

	int is_blocking(int t, int x, int y) const;
	int is_boundary(int pt, int x, int y) const;
	int find_next_boundary(int pt, int *x, int *y, int dm, int *em, bool reverse) const;
	void photoelectric_effect(int nx, int ny);
	int do_move(int i, int x, int y, float nxf, float nyf);
	void MoveStickmanHead(int i, int x, int y);
	bool move(int i, int x, int y, float nxf, float nyf);
	int try_move(int i, int x, int y, int nx, int ny);
	int eval_move(int pt, int nx, int ny, unsigned *rr) const;

	struct PlanMoveResult
	{
		int fin_x, fin_y, clear_x, clear_y;
		float fin_xf, fin_yf, clear_xf, clear_yf;
		float vx, vy;
	};
	template<bool UpdateEmap, class Sim>
	static PlanMoveResult PlanMove(Sim &sim, int i, int x, int y);

	bool IsWallBlocking(int x, int y, int type) const;
	void create_cherenkov_photon(int pp);
	void create_gain_photon(int pp);
	void kill_part(int i);
	bool FloodFillPmapCheck(int x, int y, int type) const;
	int flood_prop(int x, int y, std::span<const AccessProperty> changeProperties);
	bool flood_water(int x, int y, int i);
	void LevelLiquids();
	VisitedMap flooded, calmLiquid, restingLiquid; // empty until they are needed
	std::vector<Vec2<int>> calmPixels, liquidSurface, toFlood; // only used by LevelLiquids
	void SetGravityMass(int x, int y, float mass); // adds to what is there with physicsFixes
	int FloodINST(int x, int y);
	void detach(int i);
	bool part_change_type(int i, int x, int y, int t);
	//int InCurrentBrush(int i, int j, int rx, int ry);
	//int get_brush_flags();
	int create_part(int p, int x, int y, int t, int v = -1);
	int createPartTempVel(int i, int x, int y, int t);
	void delete_part(int x, int y);
	void get_sign_pos(int i, int *x0, int *y0, int *w, int *h);
	int is_wire(int x, int y);
	int is_wire_off(int x, int y);
	void set_emap(int x, int y);
	int parts_avg(int ci, int ni, int t);
	virtual void UpdateParticles(int start, int end) = 0; // Dispatches an update to the range [start, end).
	void SimulateGoL();
	void RecalcFreeParticles(bool do_life_dec);
	void CheckStacking();
	void BeforeSim(bool willUpdate);
	void AfterSim();
	void clear_area(int area_x, int area_y, int area_w, int area_h);

	void SetEdgeMode(int newEdgeMode);
	void SetDecoSpace(int newDecoSpace);

	//Drawing Deco
	void ApplyDecoration(int x, int y, int colR, int colG, int colB, int colA, int mode);
	void ApplyDecorationPoint(int x, int y, int colR, int colG, int colB, int colA, int mode, Brush const &cBrush);
	void ApplyDecorationLine(int x1, int y1, int x2, int y2, int colR, int colG, int colB, int colA, int mode, Brush const &cBrush);
	void ApplyDecorationBox(int x1, int y1, int x2, int y2, int colR, int colG, int colB, int colA, int mode);
	bool ColorCompare(const RendererFrame &frame, int x, int y, int replaceR, int replaceG, int replaceB);
	void ApplyDecorationFill(const RendererFrame &frame, int x, int y, int colR, int colG, int colB, int colA, int replaceR, int replaceG, int replaceB);

	//Drawing Walls
	int CreateWalls(int x, int y, int rx, int ry, int wall, Brush const *cBrush);
	void CreateWallLine(int x1, int y1, int x2, int y2, int rx, int ry, int wall, Brush const *cBrush);
	void CreateWallBox(int x1, int y1, int x2, int y2, int wall);
	int FloodWalls(int x, int y, int wall, int bm);

	//Drawing Particles
	int CreateParts(int p, int positionX, int positionY, int c, Brush const &cBrush, int flags);
	int CreateParts(int p, int x, int y, int rx, int ry, int c, int flags);
	int CreatePartFlags(int p, int x, int y, int c, int flags);
	void CreateLine(int x1, int y1, int x2, int y2, int c, Brush const &cBrush, int flags);
	void CreateLine(int x1, int y1, int x2, int y2, int c);
	void CreateBox(int p, int x1, int y1, int x2, int y2, int c, int flags);
	int FloodParts(int x, int y, int c, int cm, int flags);

	void GetGravityField(int x, int y, float particleGrav, float newtonGrav, float & pGravX, float & pGravY) const;

	int get_wavelength_bin(int *wm);
	struct GetNormalResult
	{
		bool success;
		float nx, ny;
		int lx, ly, rx, ry;
	};
	GetNormalResult get_normal(int pt, int x, int y, float dx, float dy) const;
	template<bool PhotoelectricEffect, class Sim>
	static GetNormalResult get_normal_interp(Sim &sim, int pt, float x0, float y0, float dx, float dy);
	void clear_sim();

	// Also clears the simulation. Must be at least CELLS, throws std::bad_alloc.
	void SetWorldSize(Vec2<int> newCells);

	// Moves everything by shift, in cells. What doesn't fit in the new size is lost, the rest is unchanged.
	// If there is not enough memory, throws std::bad_alloc and changes nothing.
	void ResizeWorld(Vec2<int> newCells, Vec2<int> shift);

	// The smallest rectangle, in cells, with all particles, walls, and signs.
	Rect<int> GetContentCells() const;
	Simulation();
	virtual ~Simulation();

	void EnableNewtonianGravity(bool enable);

	FrameTime *frameTime = nullptr;

	static std::unique_ptr<Simulation> Factory();

private:
	template<class Func>
	void ForEachCellMap(Func func); // calls func(map, value for empty space)
	void ClearParticleMaps();
	void ResizeMaps(Vec2<int> newCells, Vec2<int> shift);
	CoordStack& getCoordStackSingleton();

	void ResetNewtonianGravity(GravityInput newGravIn, GravityOutput newGravOut);
	void DispatchNewtonianGravity();
	void UpdateGravityMask();
};
