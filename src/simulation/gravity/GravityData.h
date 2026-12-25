#pragma once
#include "common/Plane.h"
#include "SimulationConfig.h"
#include <cstdint>
#include <vector>

template<class Item>
using GravityPlane = PlaneAdapter<std::vector<Item>>;

struct GravityInput
{
	GravityPlane<float> mass;
	GravityPlane<uint32_t> mask;
	static_assert(sizeof(float) == sizeof(uint32_t));

	explicit GravityInput(Vec2<int> cells) : mass(cells, 0.f), mask(cells, UINT32_C(0xFFFFFFFF))
	{
	}
};

struct GravityOutput
{
	GravityPlane<float> forceX;
	GravityPlane<float> forceY;

	explicit GravityOutput(Vec2<int> cells) : forceX(cells, 0.f), forceY(cells, 0.f)
	{
	}
};
