#pragma once
#include "SimulationConfig.h"
#include "Pixel.h"
#include "common/Vec2.h"
#include <algorithm>
#include <vector>

// A picture of an area of the world. Positions are those in the world, only those in the area are valid.
class RendererFrame
{
	std::vector<pixel> pixels;
	Rect<int> area = RectSized(Vec2{ 0, 0 }, Vec2{ 0, 0 });

	size_t Index(Vec2<int> p) const
	{
		return size_t(p.Y - area.pos.Y) * size_t(area.size.X) + size_t(p.X - area.pos.X);
	}

public:
	const Rect<int> &Area() const
	{
		return area;
	}

	// Keeps the pixels that are in both the old and the new area, others become black.
	void SetArea(Rect<int> newArea)
	{
		if (newArea == area)
		{
			return;
		}
		RendererFrame other;
		other.area = newArea;
		other.pixels.resize(size_t(newArea.size.X) * size_t(newArea.size.Y));
		if (auto both = area & newArea)
		{
			for (int y = both.pos.Y; y < both.pos.Y + both.size.Y; y++)
			{
				std::copy_n(RowIterator({ both.pos.X, y }), both.size.X, other.RowIterator({ both.pos.X, y }));
			}
		}
		std::swap(*this, other);
	}

	// Everything in the world has moved.
	void Shift(Vec2<int> shift)
	{
		area.pos += shift;
	}

	Vec2<int> Size() const
	{
		return area.size;
	}

	std::vector<pixel>::iterator RowIterator(Vec2<int> p)
	{
		return pixels.begin() + Index(p);
	}

	std::vector<pixel>::const_iterator RowIterator(Vec2<int> p) const
	{
		return pixels.begin() + Index(p);
	}

	pixel *data()
	{
		return pixels.data();
	}

	const pixel *data() const
	{
		return pixels.data();
	}

	pixel &operator [](Vec2<int> p)
	{
		return pixels[Index(p)];
	}

	const pixel &operator [](Vec2<int> p) const
	{
		return pixels[Index(p)];
	}
};

struct RendererStats
{
	int foundParticles = 0;
	float hdispLimitMin = 0;
	float hdispLimitMax = 0;
	bool hdispLimitValid = false;
};
