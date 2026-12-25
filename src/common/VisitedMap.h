#pragma once
#include "common/Vec2.h"
#include <algorithm>
#include <vector>

// Remembers which items of a map have been visited. Starting again does not take longer for big maps.
class VisitedMap
{
	std::vector<unsigned int> visits;
	Vec2<int> size = { 0, 0 };
	unsigned int current = 0;

public:
	void Start(Vec2<int> newSize)
	{
		current += 1;
		if (size != newSize)
		{
			size = newSize;
			visits.assign(size_t(size.X) * size_t(size.Y), 0);
			current = 1;
		}
		else if (!current)
		{
			std::fill(visits.begin(), visits.end(), 0);
			current = 1;
		}
	}

	bool Contains(int x, int y) const
	{
		return visits[size_t(y) * size_t(size.X) + size_t(x)] == current;
	}

	void Add(int x, int y)
	{
		visits[size_t(y) * size_t(size.X) + size_t(x)] = current;
	}
};
