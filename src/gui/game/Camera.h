#pragma once
#include "common/Vec2.h"

// Maps the part of the simulation that is visible to the part of the window that shows it, which is
// always RES in size. By default, they are the same.
class Camera
{
	Vec2<int> world;
	double scale = 1.0; // window pixels per particle
	double originX = 0.0; // position of the top left corner of the view, in particles
	double originY = 0.0; // what is around the simulation is only shown if scale is less than 1

	void Clamp();
	void SetScale(double newScale, Vec2<int> anchor);

public:
	static constexpr double maxScale = 16.0;

	Camera();

	Vec2<int> GetWorld() const
	{
		return world;
	}

	double GetMinScale() const; // the whole world fits

	double GetScale() const
	{
		return scale;
	}

	Vec2<double> GetOrigin() const
	{
		return { originX, originY };
	}

	bool IsIdentity() const
	{
		return scale == 1.0 && originX == 0.0 && originY == 0.0;
	}

	void Reset();
	void SetWorld(Vec2<int> newWorld, Vec2<int> shift); // shift is how far the contents have moved
	void Set(double newScale, Vec2<double> newOrigin);

	// Zoom by a number of steps, positive is closer, keeping what is under anchor in place.
	void Zoom(int steps, Vec2<int> anchor);

	// The part of the world that is visible, and what is visible around it.
	Rect<int> GetVisibleArea() const;

	// Move the view by this many window pixels.
	void Pan(Vec2<int> offset);

	Vec2<int> WindowToWorld(Vec2<int> point) const;
	Vec2<int> WorldToWindow(Vec2<int> point) const;
};
