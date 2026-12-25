#pragma once

#include "LuaLuna.h"
#include "LuaComponent.h"

namespace ui
{
	class DropDown;
}

class LuaDropdown : public LuaComponent
{
	ui::DropDown *dropDown;
	std::vector<String> texts;
	LuaComponentCallback actionFunction;

	void SetOptions(std::vector<String> newOptions);
	void TriggerAction();
	int action(lua_State *L);
	int options(lua_State *L);
	int selected(lua_State *L);

public:
	static const char className[];
	static Luna<LuaDropdown>::RegType methods[];

	LuaDropdown(lua_State *L);
};
