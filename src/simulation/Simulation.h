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
#include "common/tpt-rand.h"
#include "gravity/Gravity.h"
#include "graphics/RendererFrame.h"
#include "Element.h"
#include "SimulationConfig.h"
#include "SimulationSettings.h"
#include <cstring>
#include <cstddef>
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
	int pfree;

public:
	std::array<Particle, MAX_NPART> data;
	// initialized in clear_sim
	int active;
	// how many particles there can be, depends on the size of the simulation
	int limit = NPART;

	operator const Particle *() const
	{
		return data.data();
	}

	operator Particle *()
	{
		return data.data();
	}

	Parts()
	{
		Reset();
	}

	Parts(const Parts &other) = default;

	Parts &operator =(const Parts &other)
	{
		std::copy(other.data.begin(), other.data.begin() + other.active, data.begin());
		active = other.active;
		limit = other.limit;
		pfree = other.pfree;
		return *this;
	}

	Parts(const Parts &&other) = delete;
	Parts &operator =(const Parts &&other) = delete;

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
	// The size of the simulation. The maps below are big enough for MAXCELLS, only the
	// top left part of them is used if the simulation is smaller. Change with SetWorldSize.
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

	GravityInput gravIn;
	GravityOutput gravOut; // invariant: when grav is empty, this is in its default-constructed state
	bool gravForceRecalc = true;
	std::vector<sign> signs;

	int currentTick = 0;
	int emp_decor = 0;

	playerst player;
	playerst player2;
	fighterst fighters[MAX_FIGHTERS]; //Defined in Stickman.h

	float vx[MAX_YCELLS][MAX_XCELLS];
	float vy[MAX_YCELLS][MAX_XCELLS];
	float pv[MAX_YCELLS][MAX_XCELLS];
	float hv[MAX_YCELLS][MAX_XCELLS];

	unsigned char bmap[MAX_YCELLS][MAX_XCELLS];
	unsigned char emap[MAX_YCELLS][MAX_XCELLS];

	Parts parts;

	int aheat_enable = 0;
	int edgeMode = EDGE_VOID;

	bool useLuaCallbacks = false;
};

struct RenderableSimulation : public RenderableSimulationState
{
	int pmap[MAX_YRES][MAX_XRES];
	int photons[MAX_YRES][MAX_XRES];

	RenderableSimulation() = default;
	RenderableSimulation(const RenderableSimulation &) = delete;

	// Maps are as wide and high as the largest world. Clearing and copying happens in every frame, so
	// these leave out the part that is not in use.
	template<class Item>
	void ClearMap(Item (&map)[MAX_YRES][MAX_XRES]) const
	{
		for (int y = 0; y < yres; y++)
		{
			std::fill_n(&map[y][0], xres, Item{});
		}
	}

	template<class Item>
	void CopyMap(const Item (&from)[MAX_YRES][MAX_XRES], Item (&to)[MAX_YRES][MAX_XRES]) const
	{
		for (int y = 0; y < yres; y++)
		{
			std::copy_n(&from[y][0], xres, &to[y][0]);
		}
	}

	RenderableSimulation &operator =(const RenderableSimulation &other)
	{
		RenderableSimulationState::operator =(other);
		CopyMap(other.pmap, pmap);
		CopyMap(other.photons, photons);
		return *this;
	}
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
	unsigned int gol[MAX_YRES][MAX_XRES][5];

	float fvx[MAX_YCELLS][MAX_XCELLS];
	float fvy[MAX_YCELLS][MAX_XCELLS];
	int Element_LOLZ_lolz[MAX_XRES/9][MAX_YRES/9];
	int Element_LOVE_love[MAX_XRES/9][MAX_YRES/9];
	int Element_PSTN_tempParts[std::max(MAX_XRES, MAX_YRES)];
	int Element_PPIP_ppip_changed;

	unsigned int pmap_count[MAX_YRES][MAX_XRES];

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
	int flood_prop(int x, int y, const AccessProperty &changeProperty);
	bool flood_water(int x, int y, int i);
	std::vector<char> noAir; // pixels that have liquid, or a gap that it has left and air has not reached
	std::vector<Vec2<int>> liquidPixels; // those pixels in the last frame
	void FillLiquidGaps();
	bool IsLiquidExposed(int x, int y) const; // to air, not to a gap that is about to be filled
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

	// Also clears the simulation. Must be between CELLS and MAXCELLS.
	void SetWorldSize(Vec2<int> newCells);

	// Moves everything by shift, in cells. What doesn't fit in the new size is lost, the rest is unchanged.
	void ResizeWorld(Vec2<int> newCells, Vec2<int> shift);

	// The smallest rectangle, in cells, with all particles, walls, and signs.
	Rect<int> GetContentCells() const;
	Simulation();
	virtual ~Simulation();

	void EnableNewtonianGravity(bool enable);

	FrameTime *frameTime = nullptr;

	static std::unique_ptr<Simulation> Factory();

private:
	CoordStack& getCoordStackSingleton();

	void ResetNewtonianGravity(GravityInput newGravIn, GravityOutput newGravOut);
	void DispatchNewtonianGravity();
	void UpdateGravityMask();
};
