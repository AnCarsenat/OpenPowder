#pragma once
#include "common/Vec2.h"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <type_traits>
#include <vector>

// Points into a Map2D. Small enough to be passed by value, item at (x, y) is view[y][x].
template<class Item>
class MapView
{
protected:
	Item *zero = nullptr; // item at (0, 0)
	ptrdiff_t stride = 0;
	Vec2<int> size = { 0, 0 };

public:
#ifdef CHECK_MAP_BOUNDS
	template<class RowItem>
	struct Row
	{
		RowItem *first;
		int size;

		RowItem &operator [](int x) const
		{
			if (x < 0 || x >= size)
			{
				fprintf(stderr, "runtime error: column %i of a map that has %i\n", x, size);
				abort();
			}
			return first[x];
		}

		operator RowItem *() const
		{
			return first;
		}
	};

	void CheckRow(int y) const
	{
		if (y < 0 || y >= size.Y)
		{
			fprintf(stderr, "runtime error: row %i of a map that has %i\n", y, size.Y);
			abort();
		}
	}

	Row<Item> operator [](int y)
	{
		CheckRow(y);
		return { zero + y * stride, size.X };
	}

	Row<const Item> operator [](int y) const
	{
		CheckRow(y);
		return { zero + y * stride, size.X };
	}
#else
	Item *operator [](int y)
	{
		return zero + y * stride;
	}

	const Item *operator [](int y) const
	{
		return zero + y * stride;
	}
#endif

	Vec2<int> Size() const
	{
		return size;
	}
};

// A map whose size is only known at run time, and that can grow on all sides without moving what is in
// it: there can be spare room around it. New memory is zero, and the system does not have to provide any
// for the parts of a map that are never written to.
template<class Item>
class Map2D : public MapView<Item>
{
	static_assert(std::is_trivially_copyable_v<Item>);
	using MapView<Item>::zero;
	using MapView<Item>::stride;
	using MapView<Item>::size;

	// Some code looks at the neighbours of what is on the edge without checking.
	static constexpr auto guard = 8;

	struct Deleter
	{
		void operator ()(Item *ptr) const
		{
			std::free(ptr);
		}
	};
	std::unique_ptr<Item, Deleter> memory;
	Vec2<int> before = { 0, 0 }; // spare room on the left and on the top
	Vec2<int> capacity = { 0, 0 };

public:
	Map2D() = default;

	explicit Map2D(Vec2<int> newSize, Vec2<int> spare = { 0, 0 }) // spare is for each side
	{
		size = newSize;
		before = spare;
		capacity = newSize + spare * 2;
		stride = ptrdiff_t(capacity.X) + 2 * guard;
		auto rows = size_t(capacity.Y) + 2 * guard;
		memory.reset(static_cast<Item *>(std::calloc(rows * size_t(stride), sizeof(Item))));
		if (!memory)
		{
			throw std::bad_alloc();
		}
		zero = memory.get() + (before.Y + guard) * stride + before.X + guard;
	}

	Map2D(const Map2D &other)
	{
		*this = other;
	}

	Map2D &operator =(const Map2D &other)
	{
		if (this != &other)
		{
			if (size != other.size)
			{
				*this = Map2D(other.size);
			}
			for (int y = 0; y < size.Y; y++)
			{
				std::copy_n(other.zero + y * other.stride, size.X, zero + y * stride);
			}
		}
		return *this;
	}

	Map2D(Map2D &&other) noexcept
	{
		*this = std::move(other);
	}

	Map2D &operator =(Map2D &&other) noexcept
	{
		std::swap(zero, other.zero);
		std::swap(stride, other.stride);
		std::swap(size, other.size);
		std::swap(memory, other.memory);
		std::swap(before, other.before);
		std::swap(capacity, other.capacity);
		return *this;
	}

	void Fill(Rect<int> area, Item item)
	{
		area &= size.OriginRect();
		for (int y = area.pos.Y; y < area.pos.Y + area.size.Y; y++)
		{
			std::fill_n(zero + y * stride + area.pos.X, area.size.X, item);
		}
	}

	void Fill(Item item)
	{
		Fill(size.OriginRect(), item);
	}

	void CopyFrom(const Map2D &other, Rect<int> area, Vec2<int> shift = { 0, 0 }) // area is in other
	{
		for (int y = area.pos.Y; y < area.pos.Y + area.size.Y; y++)
		{
			std::copy_n(other.zero + y * other.stride + area.pos.X, area.size.X, zero + (y + shift.Y) * stride + area.pos.X + shift.X);
		}
	}

	bool IsRowZero(int y) const
	{
		static_assert(sizeof(Item) == 1);
		auto *row = zero + y * stride;
		return !row[0] && !std::memcmp(row, row + 1, size.X - 1);
	}

	// Fills everything except area.
	void FillAround(Rect<int> area, Item item)
	{
		auto end = area.pos + area.size;
		Fill(RectSized(Vec2{ 0, 0 }, Vec2{ size.X, area.pos.Y }), item);
		Fill(RectSized(Vec2{ 0, end.Y }, Vec2{ size.X, size.Y - end.Y }), item);
		Fill(RectSized(Vec2{ 0, area.pos.Y }, Vec2{ area.pos.X, area.size.Y }), item);
		Fill(RectSized(Vec2{ end.X, area.pos.Y }, Vec2{ size.X - end.X, area.size.Y }), item);
	}

	// Whether there is enough spare room to grow to newSize, with shift more on the left and on the top.
	bool CanGrow(Vec2<int> newSize, Vec2<int> shift) const
	{
		return shift.X >= 0 && shift.Y >= 0 && newSize.X >= size.X + shift.X && newSize.Y >= size.Y + shift.Y &&
		       before.X >= shift.X && before.Y >= shift.Y &&
		       before.X - shift.X + newSize.X <= capacity.X && before.Y - shift.Y + newSize.Y <= capacity.Y;
	}

	// Doesn't move anything in memory. The new parts have whatever was written there.
	void Grow(Vec2<int> newSize, Vec2<int> shift)
	{
		before -= shift;
		zero -= shift.Y * stride + shift.X;
		size = newSize;
	}

	std::vector<Item> ToVector() const
	{
		std::vector<Item> items;
		items.reserve(size_t(size.X) * size_t(size.Y));
		for (int y = 0; y < size.Y; y++)
		{
			items.insert(items.end(), zero + y * stride, zero + y * stride + size.X);
		}
		return items;
	}

	void FromVector(const std::vector<Item> &items)
	{
		assert(items.size() == size_t(size.X) * size_t(size.Y));
		for (int y = 0; y < size.Y; y++)
		{
			std::copy_n(items.data() + size_t(y) * size_t(size.X), size.X, zero + y * stride);
		}
	}
};
