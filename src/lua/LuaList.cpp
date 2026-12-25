#include "LuaList.h"
#include "LuaScriptInterface.h"
#include "gui/interface/ListBox.h"

const char LuaList::className[] = "list";

#define method(class, name) {#name, &class::name}
Luna<LuaList>::RegType LuaList::methods[] = {
	method(LuaList, action),
	method(LuaList, items),
	method(LuaList, selected),
	method(LuaList, position),
	method(LuaList, size),
	method(LuaList, visible),
	{nullptr, nullptr}
};

LuaList::LuaList(lua_State *L) :
	LuaComponent(L)
{
	int posX = luaL_optinteger(L, 1, 0);
	int posY = luaL_optinteger(L, 2, 0);
	int sizeX = luaL_optinteger(L, 3, 10);
	int sizeY = luaL_optinteger(L, 4, 10);
	std::vector<String> newItems;
	if (!lua_isnoneornil(L, 5))
	{
		newItems = CheckStringList(L, 5);
	}
	listBox = new ui::ListBox(ui::Point(posX, posY), ui::Point(sizeX, sizeY));
	component = listBox;
	listBox->SetItems(newItems);
	listBox->SetOnSelect([this] { TriggerAction(); });
}

int LuaList::items(lua_State *L)
{
	if (lua_gettop(L))
	{
		listBox->SetItems(CheckStringList(L, 1));
		return 0;
	}
	lua_newtable(L);
	auto &items = listBox->GetItems();
	for (int i = 0; i < int(items.size()); i++)
	{
		tpt_lua_pushString(L, items[i]);
		lua_rawseti(L, -2, i + 1);
	}
	return 1;
}

int LuaList::selected(lua_State *L)
{
	if (lua_gettop(L))
	{
		int index = luaL_optinteger(L, 1, 0);
		if (index < 0 || index > int(listBox->GetItems().size()))
		{
			return luaL_error(L, "There is no item %d", index);
		}
		listBox->SetSelected(index - 1);
		return 0;
	}
	auto index = listBox->GetSelected();
	if (index < 0)
	{
		return 0;
	}
	lua_pushinteger(L, index + 1);
	tpt_lua_pushString(L, listBox->GetItems()[index]);
	return 2;
}

int LuaList::action(lua_State *L)
{
	return actionFunction.CheckAndAssignArg1(L);
}

void LuaList::TriggerAction()
{
	if (actionFunction)
	{
		actionFunction.Push(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, owner_ref);
		auto index = listBox->GetSelected();
		lua_pushinteger(L, index + 1);
		tpt_lua_pushString(L, listBox->GetItems()[index]);
		if (tpt_lua_pcall(L, 3, 0, 0, eventTraitInterface))
		{
			ci->Log(CommandInterface::LogError, LuaGetError());
		}
	}
}
