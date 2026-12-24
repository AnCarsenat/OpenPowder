#pragma once
#include "SimulationConfig.h"
#include "Pixel.h"
#include "common/Plane.h"
#include <array>

constexpr auto RendererFrameSize = Vec2<int>{ MAXRES.X + BARSIZE, MAXRES.Y };
using RendererFrame = PlaneAdapter<std::array<pixel, RendererFrameSize.X * RendererFrameSize.Y>, RendererFrameSize.X, RendererFrameSize.Y>;

struct RendererStats
{
	int foundParticles = 0;
	float hdispLimitMin = 0;
	float hdispLimitMax = 0;
	bool hdispLimitValid = false;
};
