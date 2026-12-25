#include "simulation/ToolCommon.h"
#include <algorithm>

static int perform(SimTool *tool, Simulation * sim, Particle * cpart, int x, int y, int brushX, int brushY, float strength);

void SimTool::Tool_PGRV()
{
	Identifier = "DEFAULT_TOOL_PGRV";
	Name = "PGRV";
	Colour = 0xCCCCFF_rgb;
	Description = "Creates a short-lasting gravity well.";
	Perform = &perform;
}

static int perform(SimTool *tool, Simulation * sim, Particle * cpart, int x, int y, int brushX, int brushY, float strength)
{
	auto &mass = sim->gravIn.mass[Vec2{ x, y } / CELL];
	auto wanted = strength * 5.0f;
	mass = sim->physicsFixes ? std::max(mass, wanted) : wanted; // don't weaken what is there
	return 1;
}
