#pragma once

#include "LuaLuna.h"
#include "LuaSmartRef.h"
#include <vector>

namespace ui
{
	class Component;
}

class LuaScriptInterface;
class LuaWindow;
class LuaPanel;

class LuaComponentCallback : public LuaSmartRef
{
public:
	using LuaSmartRef::LuaSmartRef;
	int CheckAndAssignArg1(lua_State *L);
};

std::vector<String> CheckStringList(lua_State *L, int index); // raises an error if it is something else

class LuaComponent
{
protected:
	ui::Component * component;
	lua_State *L;
	LuaWindow * parent = nullptr;
	LuaPanel * parentPanel = nullptr;

	int position(lua_State *L);
	int size(lua_State *L);
	int visible(lua_State *L);
public:
	LuaScriptInterface * ci;
	int owner_ref;

	ui::Component * GetComponent() { return component; }
	void SetParentWindow(LuaWindow *parent) { this->parent = parent; }
	void SetParentPanel(LuaPanel *panel) { this->parentPanel = panel; }
	static LuaComponent *Check(lua_State *L, int index); // raises an error if it is something else
	LuaComponent(lua_State *L);
	~LuaComponent();
};
