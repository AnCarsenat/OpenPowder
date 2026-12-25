#include "LuaDropdown.h"
#include "LuaScriptInterface.h"
#include "gui/interface/DropDown.h"

const char LuaDropdown::className[] = "dropdown";

#define method(class, name) {#name, &class::name}
Luna<LuaDropdown>::RegType LuaDropdown::methods[] = {
	method(LuaDropdown, action),
	method(LuaDropdown, options),
	method(LuaDropdown, selected),
	method(LuaDropdown, position),
	method(LuaDropdown, size),
	method(LuaDropdown, visible),
	{nullptr, nullptr}
};

LuaDropdown::LuaDropdown(lua_State *L) :
	LuaComponent(L)
{
	int posX = luaL_optinteger(L, 1, 0);
	int posY = luaL_optinteger(L, 2, 0);
	int sizeX = luaL_optinteger(L, 3, 10);
	int sizeY = luaL_optinteger(L, 4, 10);
	std::vector<String> newOptions;
	if (!lua_isnoneornil(L, 5))
	{
		newOptions = CheckStringList(L, 5);
	}
	dropDown = new ui::DropDown(ui::Point(posX, posY), ui::Point(sizeX, sizeY));
	component = dropDown;
	SetOptions(newOptions);
	dropDown->SetActionCallback({ [this] { TriggerAction(); } });
}

void LuaDropdown::SetOptions(std::vector<String> newOptions)
{
	texts = newOptions;
	std::vector<std::pair<String, int>> numbered;
	for (int i = 0; i < int(texts.size()); i++)
	{
		numbered.push_back({ texts[i], i });
	}
	dropDown->SetOptions(numbered);
	dropDown->SetOption(0);
}

int LuaDropdown::options(lua_State *L)
{
	if (lua_gettop(L))
	{
		SetOptions(CheckStringList(L, 1));
		return 0;
	}
	lua_newtable(L);
	for (int i = 0; i < int(texts.size()); i++)
	{
		tpt_lua_pushString(L, texts[i]);
		lua_rawseti(L, -2, i + 1);
	}
	return 1;
}

int LuaDropdown::selected(lua_State *L)
{
	if (lua_gettop(L))
	{
		int index = luaL_checkinteger(L, 1);
		if (index < 1 || index > int(texts.size()))
		{
			return luaL_error(L, "There is no option %d", index);
		}
		dropDown->SetOption(index - 1);
		return 0;
	}
	if (texts.empty())
	{
		return 0;
	}
	auto index = dropDown->GetOption().second;
	lua_pushinteger(L, index + 1);
	tpt_lua_pushString(L, texts[index]);
	return 2;
}

int LuaDropdown::action(lua_State *L)
{
	return actionFunction.CheckAndAssignArg1(L);
}

void LuaDropdown::TriggerAction()
{
	if (actionFunction)
	{
		actionFunction.Push(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, owner_ref);
		auto index = dropDown->GetOption().second;
		lua_pushinteger(L, index + 1);
		tpt_lua_pushString(L, texts[index]);
		if (tpt_lua_pcall(L, 3, 0, 0, eventTraitInterface))
		{
			ci->Log(CommandInterface::LogError, LuaGetError());
		}
	}
}
