#include "LuaComponent.h"
#include "LuaScriptInterface.h"
#include "LuaWindow.h"
#include "LuaButton.h"
#include "LuaCheckbox.h"
#include "LuaDropdown.h"
#include "LuaLabel.h"
#include "LuaList.h"
#include "LuaPanel.h"
#include "LuaProgressBar.h"
#include "LuaSlider.h"
#include "LuaTextbox.h"
#include "gui/interface/Component.h"
#include "gui/interface/Window.h"

int LuaComponentCallback::CheckAndAssignArg1(lua_State *L)
{
	if (lua_type(L, 1) != LUA_TNIL)
	{
		luaL_checktype(L, 1, LUA_TFUNCTION);
	}
	LuaSmartRef::Assign(L, 1);
	return 0;
}

std::vector<String> CheckStringList(lua_State *L, int index)
{
	luaL_checktype(L, index, LUA_TTABLE);
	std::vector<String> strings;
	auto size = int(lua_objlen(L, index));
	for (int i = 1; i <= size; i++)
	{
		lua_rawgeti(L, index, i);
		strings.push_back(tpt_lua_checkString(L, -1));
		lua_pop(L, 1);
	}
	return strings;
}

template<class... Types>
static LuaComponent *GetIfAny(lua_State *L, int index)
{
	LuaComponent *component = nullptr;
	(void)((Luna<Types>::tryGet(L, index) && (component = Luna<Types>::get(Luna<Types>::tryGet(L, index)))) || ...);
	return component;
}

LuaComponent *LuaComponent::Check(lua_State *L, int index)
{
	auto *component = GetIfAny<LuaButton, LuaLabel, LuaTextbox, LuaCheckbox, LuaSlider, LuaProgressBar, LuaDropdown, LuaList, LuaPanel>(L, index);
	if (!component)
	{
		luaL_typerror(L, index, "Component");
	}
	return component;
}

LuaComponent::LuaComponent(lua_State *L) : component(nullptr), owner_ref(LUA_REFNIL)
{
	this->L = L; // I don't get how this doesn't cause crashes later on
	
	ci = static_cast<LuaScriptInterface *>(&CommandInterface::Ref());
}

int LuaComponent::position(lua_State *L)
{
	int args = lua_gettop(L);
	if(args)
	{
		luaL_checktype(L, 1, LUA_TNUMBER);
		luaL_checktype(L, 2, LUA_TNUMBER);
		component->Position = ui::Point(lua_tointeger(L, 1), lua_tointeger(L, 2));
		return 0;
	}
	else
	{
		lua_pushinteger(L, component->Position.X);
		lua_pushinteger(L, component->Position.Y);
		return 2;
	}
}

int LuaComponent::size(lua_State *L)
{
	int args = lua_gettop(L);
	if(args)
	{
		luaL_checktype(L, 1, LUA_TNUMBER);
		luaL_checktype(L, 2, LUA_TNUMBER);
		component->Size = ui::Point(lua_tointeger(L, 1), lua_tointeger(L, 2));
		component->Invalidate();
		return 0;
	}
	else
	{
		lua_pushinteger(L, component->Size.X);
		lua_pushinteger(L, component->Size.Y);
		return 2;
	}
}

int LuaComponent::visible(lua_State *L)
{
	int args = lua_gettop(L);
	if(args)
	{
		luaL_checktype(L, 1, LUA_TBOOLEAN);
		component->Visible = lua_toboolean(L, 1);
		return 0;
	}
	else
	{
		lua_pushboolean(L, component->Visible);
		return 1;
	}
}

LuaComponent::~LuaComponent()
{
	if (parent)
		parent->ClearRef(this);
	if (parentPanel)
		parentPanel->Forget(this);

	if (component)
	{
		if (component->GetParentWindow())
			component->GetParentWindow()->RemoveComponent(component);
		delete component;
	}
}
