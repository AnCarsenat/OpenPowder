/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once
#include <array>
#include <cstddef>
#include <exception>
#include <vector>

class CoordStackOverflowException: public std::exception
{
public:
	CoordStackOverflowException() { }
	const char* what() const throw() override
	{
		return "Maximum number of entries in the coordinate stack was exceeded";
	}
	~CoordStackOverflowException() throw() {}
};

class CoordStack
{
	std::vector<std::array<int, 2>> stack;
	size_t limit;

public:
	explicit CoordStack(size_t newLimit) : limit(newLimit)
	{
	}

	void SetLimit(size_t newLimit)
	{
		limit = newLimit;
	}

	void push(int x, int y)
	{
		if (stack.size() >= limit)
		{
			throw CoordStackOverflowException();
		}
		stack.push_back({ x, y });
	}

	void pop(int &x, int &y)
	{
		x = stack.back()[0];
		y = stack.back()[1];
		stack.pop_back();
	}

	int getSize() const
	{
		return int(stack.size());
	}

	void clear()
	{
		stack.clear();
	}
};
