#pragma once

#include "LuaLuna.h"
#include "LuaComponent.h"
#include <map>

namespace ui
{
	class ScrollPanel;
}

class LuaPanel : public LuaComponent
{
	ui::ScrollPanel *panel;
	std::map<LuaComponent *, LuaSmartRef> grabbedComponents;

	void UpdateHeight();
	int addComponent(lua_State *L);
	int removeComponent(lua_State *L);
	int innerHeight(lua_State *L);
	int extraHeight = 0;

public:
	static const char className[];
	static Luna<LuaPanel>::RegType methods[];

	LuaPanel(lua_State *L);
	~LuaPanel();

	void Forget(LuaComponent *component);
};
