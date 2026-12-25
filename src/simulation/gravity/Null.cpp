#include "Gravity.h"

void Gravity::Exchange(GravityOutput &gravOut, GravityInput &gravIn, bool forceRecalc, bool wait)
{
}

GravityPtr Gravity::Create(Vec2<int> cells)
{
	return GravityPtr(new Gravity());
}

void GravityDeleter::operator ()(Gravity *ptr) const
{
	delete ptr;
}
