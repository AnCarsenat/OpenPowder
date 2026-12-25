#pragma once
#include "SimulationData.h"
#include "Element.h"
#include "ElementNumbers.h"
#include <array>

#define ELEMENT_NUMBERS_ENUMERATE(name, id) constexpr int PT_ ## name = id;
ELEMENT_NUMBERS(ELEMENT_NUMBERS_ENUMERATE);
#undef ELEMENT_NUMBERS_ENUMERATE

std::array<Element, PT_NUM> const &GetElements();

// Called for every particle in every frame, and almost never gets past the first part.
inline bool SimulationData::IsHeatInsulator(const Particle &p) const
{
	if (p.type != PT_HSWC && p.type != PT_PIPE && p.type != PT_PPIP)
	{
		return elements[p.type].HeatConduct == 0;
	}
	return IsSpecialHeatInsulator(p);
}

inline float SimulationData::HeatCapacityOf(const Particle &p) const
{
	if (p.type != PT_PIPE && p.type != PT_PPIP)
	{
		return elements[p.type].HeatCapacity;
	}
	return PipeHeatCapacity(p);
}
