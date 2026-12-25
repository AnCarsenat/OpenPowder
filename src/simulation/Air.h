#pragma once
#include "SimulationConfig.h"

class Simulation;
struct RenderableSimulation;

class Air
{
	template<int constantXCells, int constantYCells>
	void update_airh_impl();
	template<int constantXCells, int constantYCells>
	void update_air_impl();

public:
	Simulation & sim;
	int airMode;
	float ambientAirTemp;
	float edgePressure;
	float edgeVelocityX;
	float edgeVelocityY;
	float vorticityCoeff;
	int convectionMode;
	float ovx[MAX_YCELLS][MAX_XCELLS];
	float ovy[MAX_YCELLS][MAX_XCELLS];
	float opv[MAX_YCELLS][MAX_XCELLS];
	float ohv[MAX_YCELLS][MAX_XCELLS]; // Ambient Heat
	unsigned char bmap_blockair[MAX_YCELLS][MAX_XCELLS];
	unsigned char bmap_blockairh[MAX_YCELLS][MAX_XCELLS];
	float kernel[9];
	void make_kernel(void);
	static float vorticity(const RenderableSimulation & sm, int y, int x);
	void update_airh(void);
	void update_air(void);
	void Clear();
	void ClearAirH();
	void Invert();
	void ApproximateBlockAirMaps(Rect<int> targetBlocks);
	Air(Simulation & sim);
};
