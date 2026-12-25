#include "LuaPanel.h"
#include "LuaScriptInterface.h"
#include "gui/interface/ScrollPanel.h"
#include <algorithm>

const char LuaPanel::className[] = "panel";

#define method(class, name) {#name, &class::name}
Luna<LuaPanel>::RegType LuaPanel::methods[] = {
	method(LuaPanel, addComponent),
	method(LuaPanel, removeComponent),
	method(LuaPanel, innerHeight),
	method(LuaPanel, position),
	method(LuaPanel, size),
	method(LuaPanel, visible),
	{nullptr, nullptr}
};

LuaPanel::LuaPanel(lua_State *L) :
	LuaComponent(L)
{
	int posX = luaL_optinteger(L, 1, 0);
	int posY = luaL_optinteger(L, 2, 0);
	int sizeX = luaL_optinteger(L, 3, 10);
	int sizeY = luaL_optinteger(L, 4, 10);
	panel = new ui::ScrollPanel(ui::Point(posX, posY), ui::Point(sizeX, sizeY));
	component = panel;
}

LuaPanel::~LuaPanel()
{
	// The components belong to Lua, the panel must not delete them.
	for (auto &[ child, ref ] : grabbedComponents)
	{
		panel->RemoveChild(child->GetComponent());
		ref.Clear();
		child->owner_ref = ref;
		child->SetParentPanel(nullptr);
	}
}

void LuaPanel::UpdateHeight()
{
	int height = extraHeight;
	for (auto &[ child, ref ] : grabbedComponents)
	{
		auto *childComponent = child->GetComponent();
		height = std::max(height, childComponent->Position.Y + childComponent->Size.Y);
	}
	panel->InnerSize = { panel->Size.X, height };
}

int LuaPanel::addComponent(lua_State *L)
{
	auto *child = LuaComponent::Check(L, 1);
	if (Luna<LuaPanel>::tryGet(L, 1))
	{
		return luaL_error(L, "A panel cannot be in another panel");
	}
	auto *childComponent = child->GetComponent();
	if (childComponent->GetParent() || childComponent->GetParentWindow())
	{
		return luaL_error(L, "The component is somewhere else already");
	}
	auto &ref = grabbedComponents[child];
	ref.Assign(L, 1);
	child->owner_ref = ref;
	child->SetParentPanel(this);
	panel->AddChild(childComponent);
	UpdateHeight();
	return 0;
}

int LuaPanel::removeComponent(lua_State *L)
{
	auto *child = LuaComponent::Check(L, 1);
	if (grabbedComponents.count(child))
	{
		Forget(child);
		UpdateHeight();
	}
	return 0;
}

void LuaPanel::Forget(LuaComponent *child)
{
	auto it = grabbedComponents.find(child);
	panel->RemoveChild(child->GetComponent());
	it->second.Clear();
	child->owner_ref = it->second;
	child->SetParentPanel(nullptr);
	grabbedComponents.erase(it);
}

int LuaPanel::innerHeight(lua_State *L)
{
	if (lua_gettop(L))
	{
		extraHeight = luaL_checkinteger(L, 1);
		UpdateHeight();
		return 0;
	}
	UpdateHeight();
	lua_pushinteger(L, panel->InnerSize.Y);
	return 1;
}
