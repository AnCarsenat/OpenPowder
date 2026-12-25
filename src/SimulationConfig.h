#pragma once
#include <cstdint>
#include <common/Vec2.h>

constexpr int MENUSIZE = 40;
constexpr int BARSIZE  = 17;

constexpr float M_GRAV = 6.67300e-1f;

//CELL, the size of the pressure, gravity, and wall maps. Larger than 1 to prevent extreme lag
constexpr int CELL = 4;
constexpr Vec2<int> CELLS = Vec2(153, 96);
constexpr Vec2<int> RES = CELLS * CELL;

constexpr int XCELLS = CELLS.X;
constexpr int YCELLS = CELLS.Y;
constexpr int NCELL  = XCELLS * YCELLS;
constexpr int XRES   = RES.X;
constexpr int YRES   = RES.Y;
constexpr int NPART  = XRES * YRES;

// CELLS and everything derived from it above is the size of the simulation in the official game, and also
// the only size that the official server accepts. Simulations can be bigger at run time, as far as there is
// memory for it; see Simulation::SetWorldSize and WorldMemory.
constexpr Vec2<int> LARGE_CELLS = Vec2(255, 160); // for those who want a big world from the start
constexpr int MAX_WORLD_CELLS = 1 << 18; // along one side, more is too far away for the precision of floats

constexpr int64_t MAX_WORLD_AREA = 1 << 22; // in cells, saves of bigger worlds would be refused for being too big

constexpr bool ValidWorldSize(Vec2<int> cells)
{
	return cells.X >= CELLS.X && cells.Y >= CELLS.Y && cells.X <= MAX_WORLD_CELLS && cells.Y <= MAX_WORLD_CELLS && int64_t(cells.X) * cells.Y <= MAX_WORLD_AREA;
}

constexpr int MAX_WORLD_MEMORY = 8192; // in MB

// About how much memory a world of this size needs, in bytes, without particles.
constexpr int64_t WorldMemory(Vec2<int> cells)
{
	return int64_t(cells.X) * cells.Y * (CELL * CELL * 48 + 128);
}

constexpr int XCNTR = XRES / 2;
constexpr int YCNTR = YRES / 2;

constexpr Vec2<int> WINDOW = RES + Vec2(BARSIZE, MENUSIZE);

constexpr int WINDOWW = WINDOW.X;
constexpr int WINDOWH = WINDOW.Y;

constexpr int MAXSIGNS = 16;

constexpr int   ISTP            = CELL / 2;
constexpr float CFDS            = 4.0f / CELL;
constexpr float MAX_VELOCITY = 1e4f;

//Air constants
constexpr float AIR_TSTEPP = 0.3f;
constexpr float AIR_TSTEPV = 0.4f;
constexpr float AIR_VADV   = 0.3f;
constexpr float AIR_VLOSS  = 0.999f;
constexpr float AIR_PLOSS  = 0.9999f;

constexpr int NGOL = 24;

enum DefaultBrushes
{
	BRUSH_CIRCLE,
	BRUSH_SQUARE,
	BRUSH_TRIANGLE,
	NUM_DEFAULTBRUSHES,
};

//Photon constants
constexpr int SURF_RANGE     = 10;
constexpr int NORMAL_MIN_EST =  3;
constexpr int NORMAL_INTERP  = 20;
constexpr int NORMAL_FRAC    = 16;

constexpr auto REFRACT = UINT32_C(0x80000000);

/* heavy flint glass, for awesome refraction/dispersion
   this way you can make roof prisms easily */
constexpr float GLASS_IOR  = 1.9f;
constexpr float GLASS_DISP = 0.07f;

constexpr float R_TEMP = 22;
