#include "simulation/ToolCommon.h"
#include <algorithm>

static int perform(SimTool *tool, Simulation * sim, Particle * cpart, int x, int y, int brushX, int brushYy, float strength);

void SimTool::Tool_NGRV()
{
	Identifier = "DEFAULT_TOOL_NGRV";
	Name = "NGRV";
	Colour = 0xAACCFF_rgb;
	Description = "Creates a short-lasting negative gravity well.";
	Perform = &perform;
}

static int perform(SimTool *tool, Simulation * sim, Particle * cpart, int x, int y, int brushX, int brushYy, float strength)
{
	auto &mass = sim->gravIn.mass[Vec2{ x, y } / CELL];
	auto wanted = strength * -5.0f;
	mass = sim->physicsFixes ? std::min(mass, wanted) : wanted; // don't weaken what is there
	return 1;
}
