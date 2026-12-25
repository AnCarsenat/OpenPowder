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

	// How far the view can go past the edges, in window pixels.
	constexpr auto outsideMargin = 32.0;

	// Further out, every step shows twice the area.
	double StepOut(double scale)
	{
		if (scale > scaleSteps.front() + epsilon)
		{
			return *(std::lower_bound(scaleSteps.begin(), scaleSteps.end(), scale - epsilon) - 1);
		}
		auto steps = std::floor(2.0 * std::log2(scaleSteps.front() / scale) + 0.01) + 1.0;
		return scaleSteps.front() * std::exp2(-steps / 2.0);
	}

	double StepIn(double scale)
	{
		if (scale > scaleSteps.front() - epsilon)
		{
			auto it = std::upper_bound(scaleSteps.begin(), scaleSteps.end(), scale + epsilon);
			return it == scaleSteps.end() ? Camera::maxScale : *it;
		}
		auto steps = std::ceil(2.0 * std::log2(scaleSteps.front() / scale) - 0.01) - 1.0;
		return scaleSteps.front() * std::exp2(-steps / 2.0);
	}
}

Camera::Camera() : world(RES)
{
}

double Camera::GetMinScale() const
{
	return std::min({ scaleSteps.front(), (RES.X - 2 * outsideMargin) / world.X, (RES.Y - 2 * outsideMargin) / world.Y });
}

void Camera::Clamp()
{
	auto clampAxis = [this](double origin, int viewSize, int worldSize) {
		origin = std::round(origin * scale) / scale;
		auto last = worldSize - viewSize / scale;
		// The standard world fills the window, there is nothing to see around it unless zoomed out.
		auto margin = scale < 1.0 || world != RES ? outsideMargin / scale : 0.0;
		return std::clamp(origin, std::min(0.0, last) - margin, std::max(0.0, last) + margin);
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

void Camera::SetWorld(Vec2<int> newWorld, Vec2<int> shift)
{
	world = newWorld;
	Set(scale, { originX + shift.X, originY + shift.Y });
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
		newScale = StepIn(newScale);
	}
	for (; steps < 0; ++steps)
	{
		newScale = StepOut(newScale);
	}
	SetScale(newScale, anchor);
}

Rect<int> Camera::GetVisibleArea() const
{
	return RectBetween(WindowToWorld({ 0, 0 }), WindowToWorld(RES));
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
