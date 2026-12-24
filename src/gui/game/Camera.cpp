#include "Camera.h"
#include "SimulationConfig.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
	constexpr std::array<double, 13> scaleSteps = {{ 0.5, 0.75, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.0, 8.0, 10.0, 12.0, Camera::maxScale }};

	// Origins are multiples of the size of a window pixel, this only hides rounding errors.
	constexpr auto epsilon = 1e-6;
}

Camera::Camera() : world(RES)
{
}

double Camera::GetMinScale() const
{
	return std::min({ 1.0, double(RES.X) / world.X, double(RES.Y) / world.Y });
}

void Camera::Clamp()
{
	auto clampAxis = [this](double origin, int viewSize, int worldSize) {
		origin = std::round(origin * scale) / scale;
		return std::clamp(origin, 0.0, std::max(0.0, worldSize - viewSize / scale));
	};
	originX = clampAxis(originX, RES.X, world.X);
	originY = clampAxis(originY, RES.Y, world.Y);
}

void Camera::SetScale(double newScale, Vec2<int> anchor)
{
	newScale = std::clamp(newScale, GetMinScale(), maxScale);
	originX += anchor.X / scale - anchor.X / newScale;
	originY += anchor.Y / scale - anchor.Y / newScale;
	scale = newScale;
	Clamp();
}

void Camera::SetWorld(Vec2<int> newWorld)
{
	if (world != newWorld)
	{
		world = newWorld;
		Set(scale, GetOrigin());
	}
}

void Camera::Reset()
{
	Set(1.0, { 0.0, 0.0 });
}

void Camera::Set(double newScale, Vec2<double> newOrigin)
{
	scale = std::clamp(newScale, GetMinScale(), maxScale);
	originX = newOrigin.X;
	originY = newOrigin.Y;
	Clamp();
}

void Camera::Zoom(int steps, Vec2<int> anchor)
{
	auto newScale = scale;
	for (; steps > 0; --steps)
	{
		auto it = std::upper_bound(scaleSteps.begin(), scaleSteps.end(), newScale + epsilon);
		newScale = it == scaleSteps.end() ? maxScale : *it;
	}
	for (; steps < 0; ++steps)
	{
		auto it = std::lower_bound(scaleSteps.begin(), scaleSteps.end(), newScale - epsilon);
		newScale = it == scaleSteps.begin() ? 0.0 : *(it - 1);
	}
	SetScale(newScale, anchor);
}

void Camera::Pan(Vec2<int> offset)
{
	originX += offset.X / scale;
	originY += offset.Y / scale;
	Clamp();
}

Vec2<int> Camera::WindowToWorld(Vec2<int> point) const
{
	return {
		int(std::floor(originX + point.X / scale + epsilon)),
		int(std::floor(originY + point.Y / scale + epsilon)),
	};
}

Vec2<int> Camera::WorldToWindow(Vec2<int> point) const
{
	return {
		int(std::ceil((point.X - originX) * scale - epsilon)),
		int(std::ceil((point.Y - originY) * scale - epsilon)),
	};
}
