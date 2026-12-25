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

	// With Simulation::physicsFixes, particles see the velocity that the air had when the frame began,
	// and change it together when it ends. Otherwise each one sees what those with a lower ID did, which
	// blows things to where these are, usually the top left.
	struct ParticleEffect
	{
		float loss = 1.0f;
		float dragX = 0.0f;
		float dragY = 0.0f;
		int count = 0;
	};
	bool collectEffects = false;
	float frameVx[MAX_YCELLS][MAX_XCELLS];
	float frameVy[MAX_YCELLS][MAX_XCELLS];
	ParticleEffect effects[MAX_YCELLS][MAX_XCELLS];
	void BeginParticles();
	void EndParticles();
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
