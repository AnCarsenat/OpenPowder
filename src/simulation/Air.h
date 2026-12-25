#pragma once
#include "SimulationConfig.h"
#include "common/Map2D.h"

class Simulation;
struct RenderableSimulation;

class Air
{
	// Worlds that are not of the standard size are updated tile by tile. A tile is skipped if all air in it
	// and in the tiles around it is at rest, because the result would be the same air at rest.
	static constexpr int tileSize = 16; // in cells, further than anything can get in one update unless it moves
	Map2D<unsigned char> busyTiles;
	Map2D<unsigned char> activeTiles;
	Map2D<unsigned char> emptyTiles; // where ovx, ovy and opv are known to be 0
	float restingTemp = -1.0f; // air of this temperature is known to stay as it is, rounding can prevent that
	void FindActiveTiles(bool heat);
	template<class Func>
	void ForEachInactiveRow(Func func); // calls func(y, first x, last x + 1)
	bool SkipInactive(int &x, int y) const
	{
		if (activeTiles[y / tileSize][x / tileSize])
		{
			return false;
		}
		x |= tileSize - 1;
		return true;
	}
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
	void WorldResized();
	Map2D<float> ovx{ CELLS };
	Map2D<float> ovy{ CELLS };
	Map2D<float> opv{ CELLS };
	Map2D<float> ohv{ CELLS }; // Ambient Heat
	Map2D<unsigned char> bmap_blockair{ CELLS };
	Map2D<unsigned char> bmap_blockairh{ CELLS };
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
	Map2D<float> frameVx; // empty until they are needed
	Map2D<float> frameVy;
	Map2D<ParticleEffect> effects;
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
