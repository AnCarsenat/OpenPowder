#pragma once
#include "common/Plane.h"
#include "SimulationConfig.h"
#include <cstdint>
#include <vector>

template<class Item>
using GravityPlane = PlaneAdapter<std::vector<Item>, MAXCELLS.X, MAXCELLS.Y>;

struct GravityInput
{
	GravityPlane<float> mass;
	GravityPlane<uint32_t> mask;
	static_assert(sizeof(float) == sizeof(uint32_t));

	GravityInput() : mass(MAXCELLS, 0.f), mask(MAXCELLS, UINT32_C(0xFFFFFFFF))
	{
	}
};

struct GravityOutput
{
	GravityPlane<float> forceX;
	GravityPlane<float> forceY;

	GravityOutput() : forceX(MAXCELLS, 0.f), forceY(MAXCELLS, 0.f)
	{
	}
};
