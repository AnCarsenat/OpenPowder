#pragma once
#include "GravityData.h"
#include "GravityPtr.h"

class Gravity
{
protected:
	Gravity() = default;

public:
	// potentially clobbers gravIn; for worlds that are not of the standard size, preparing this takes a few
	// frames, during which gravOut does not change, unless wait is set
	void Exchange(GravityOutput &gravOut, GravityInput &gravIn, bool forceRecalc, bool wait);

	static GravityPtr Create(Vec2<int> cells);
};
