#pragma once

#include "LuaLuna.h"
#include "LuaComponent.h"

namespace ui
{
	class ListBox;
}

class LuaList : public LuaComponent
{
	ui::ListBox *listBox;
	LuaComponentCallback actionFunction;

	void TriggerAction();
	int action(lua_State *L);
	int items(lua_State *L);
	int selected(lua_State *L);

public:
	static const char className[];
	static Luna<LuaList>::RegType methods[];

	LuaList(lua_State *L);
};
