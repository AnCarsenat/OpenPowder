#include "LuaScriptInterface.h"
#include <bit>

// What mods keep in saves. Saves come from strangers, so this has to be plain data and not something that is run, and
// reading it has to cope with anything. Each value is a letter, followed by
//   n: 8 bytes, a double, lowest byte first
//   s: 4 bytes, the length, lowest byte first, and that many bytes
//   t: keys and values in turn, and an e at the end
//   T, F: nothing

constexpr auto maxDepth = 32;
constexpr auto maxSize = 1024 * 1024;

template<class Uint>
static void Append(std::vector<unsigned char> &data, Uint value)
{
	for (size_t i = 0; i < sizeof(Uint); i++)
	{
		data.push_back((unsigned char)(value >> (8 * i)));
	}
}

static std::optional<String> Pack(lua_State *L, int index, std::vector<unsigned char> &data, int depth)
{
	if (depth > maxDepth)
	{
		return "tables are nested too deep, or contain themselves";
	}
	if (data.size() > maxSize)
	{
		return "more than 1 MB of data";
	}
	switch (lua_type(L, index))
	{
	case LUA_TBOOLEAN:
		data.push_back(lua_toboolean(L, index) ? 'T' : 'F');
		break;

	case LUA_TNUMBER:
		data.push_back('n');
		Append(data, std::bit_cast<uint64_t>(double(lua_tonumber(L, index))));
		break;

	case LUA_TSTRING:
		{
			size_t size;
			auto *str = lua_tolstring(L, index, &size);
			if (size > maxSize)
			{
				return "more than 1 MB of data";
			}
			data.push_back('s');
			Append(data, uint32_t(size));
			data.insert(data.end(), str, str + size);
		}
		break;

	case LUA_TTABLE:
		if (!lua_checkstack(L, 4))
		{
			return "out of memory";
		}
		data.push_back('t');
		lua_pushnil(L);
		while (lua_next(L, index))
		{
			auto top = lua_gettop(L);
			for (auto item : { top - 1, top })
			{
				if (auto error = Pack(L, item, data, depth + 1))
				{
					lua_pop(L, 2);
					return error;
				}
			}
			lua_pop(L, 1);
		}
		data.push_back('e');
		break;

	default:
		return "cannot store a " + ByteString(luaL_typename(L, index)).FromUtf8();
	}
	return std::nullopt;
}

std::optional<String> PackModData(lua_State *L, int index, std::vector<unsigned char> &data)
{
	data.clear();
	auto error = Pack(L, index, data, 0);
	if (!error && data.size() > maxSize)
	{
		return "more than 1 MB of data";
	}
	return error;
}

template<class Uint>
static bool Take(std::span<const unsigned char> &data, Uint &value)
{
	if (data.size() < sizeof(Uint))
	{
		return false;
	}
	value = 0;
	for (size_t i = 0; i < sizeof(Uint); i++)
	{
		value |= Uint(data[i]) << (8 * i);
	}
	data = data.subspan(sizeof(Uint));
	return true;
}

// Whether not-a-number is next, which Lua does not accept as a key. Looks at the bits because comparisons do not work for
// this with -ffast-math.
static bool IsNaN(std::span<const unsigned char> data)
{
	uint64_t bits;
	if (data.empty() || data[0] != 'n')
	{
		return false;
	}
	data = data.subspan(1);
	return Take(data, bits) && (bits << 1) > (UINT64_C(0x7FF) << 53);
}

// Pushes the value if there is one. May leave more on the stack if there is not.
static bool Unpack(lua_State *L, std::span<const unsigned char> &data, int depth)
{
	if (data.empty() || depth > maxDepth || !lua_checkstack(L, 4))
	{
		return false;
	}
	auto type = data[0];
	data = data.subspan(1);
	switch (type)
	{
	case 'T':
	case 'F':
		lua_pushboolean(L, type == 'T');
		return true;

	case 'n':
		{
			uint64_t bits;
			if (!Take(data, bits))
			{
				return false;
			}
			lua_pushnumber(L, std::bit_cast<double>(bits));
		}
		return true;

	case 's':
		{
			uint32_t size;
			if (!Take(data, size) || size > data.size())
			{
				return false;
			}
			lua_pushlstring(L, reinterpret_cast<const char *>(data.data()), size);
			data = data.subspan(size);
		}
		return true;

	case 't':
		lua_newtable(L);
		while (data.size() && data[0] != 'e')
		{
			if (IsNaN(data) || !Unpack(L, data, depth + 1))
			{
				return false;
			}
			if (!Unpack(L, data, depth + 1))
			{
				return false;
			}
			lua_rawset(L, -3);
		}
		if (data.empty())
		{
			return false;
		}
		data = data.subspan(1);
		return true;
	}
	return false;
}

bool UnpackModData(lua_State *L, std::span<const unsigned char> data)
{
	auto top = lua_gettop(L);
	if (data.size() > maxSize || !Unpack(L, data, 0) || data.size())
	{
		lua_settop(L, top);
		return false;
	}
	return true;
}
