#pragma once
#include "LuaCompat.h"
#include "LuaSmartRef.h"
#include "CommandInterface.h"
#include "gui/game/GameControllerEvents.h"
#include "common/Vec2.h"
#include "graphics/Pixel.h"
#include "simulation/StructProperty.h"
#include "simulation/ElementDefs.h"
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <set>
#include <memory>
#include <list>
#include <deque>

namespace http
{
	class Request;
}

namespace LuaHttp
{
	class RequestHandle;
}

class GameView;
class Graphics;
class Renderer;
class Simulation;
class LuaComponent;

int LuaToLoggableString(lua_State *L, int n);
String LuaGetError();
void LuaGetProperty(lua_State *L, StructProperty property, intptr_t propertyAddress);
void LuaSetProperty(lua_State *L, StructProperty property, intptr_t propertyAddress, int stackPos);
void LuaSetParticleProperty(lua_State *L, int particleID, StructProperty property, intptr_t propertyAddress, int stackPos);

struct LuaStateDeleter
{
	void operator ()(lua_State *L) const
	{
		lua_close(L);
	}
};
using LuaStatePtr = std::unique_ptr<lua_State, LuaStateDeleter>;

enum UpdateMode
{
	UPDATE_AFTER,
	UPDATE_REPLACE,
	UPDATE_BEFORE,
	NUM_UPDATEMODES,
};

struct CustomElement
{
	UpdateMode updateMode = UPDATE_AFTER;
	LuaSmartRef update;
	LuaSmartRef graphics;
	LuaSmartRef ctypeDraw;
	LuaSmartRef create;
	LuaSmartRef createAllowed;
	LuaSmartRef changeType;
};

struct CustomTool
{
	bool valid = false;
	LuaSmartRef perform;
	LuaSmartRef click;
	LuaSmartRef drag;
	LuaSmartRef draw;
	LuaSmartRef drawLine;
	LuaSmartRef drawRect;
	LuaSmartRef drawFill;
	LuaSmartRef select;
};

struct NonGraphicsContext
{
	static void Die();

	void BlendPixel(Vec2<int>, RGBA);
	Vec2<int> BlendText(Vec2<int>, const String &, RGBA);
	void DrawLine(Vec2<int>, Vec2<int>, RGB);
	void BlendLine(Vec2<int>, Vec2<int>, RGBA);
	void DrawRect(Rect<int>, RGB);
	void BlendRect(Rect<int>, RGBA);
	void DrawFilledRect(Rect<int>, RGB);
	void BlendFilledRect(Rect<int>, RGBA);
	void BlendEllipse(Vec2<int>, Vec2<int>, RGBA);
	void BlendFilledEllipse(Vec2<int>, Vec2<int>, RGBA);
};

class LuaScriptInterface : public CommandInterface
{
public:
	std::list<LuaHttp::RequestHandle *> requestHandles; // must come before luaState

private:
	LuaStatePtr luaState;

	Renderer *ren;

public:
	lua_State *L{};

	GameModel *gameModel;
	GameController *gameController;
	GameView *window;
	Simulation *sim;
	Graphics *g;

	NonGraphicsContext ngc;

	std::variant<Graphics *, Renderer *, NonGraphicsContext *> GetGraphics()
	{
		if (eventTraits & eventTraitSimGraphics)
		{
			// This is ok without calling gameModel->view->PauseRendererThread() because
			// the renderer thread gets paused anyway if there are handlers
			// installed for eventTraitSimGraphics and *SimDraw events.
			return ren;
		}
		if (eventTraits & eventTraitInterfaceGraphics)
		{
			return g;
		}
		return &ngc;
	}

	std::vector<CustomElement> customElements; // must come after luaState
	std::vector<CustomTool> customTools;

	EventTraits eventTraits = eventTraitNone;

	bool luacon_hasLastError = false;
	String lastCode;

	int textInputRefcount = 0;
	long unsigned int luaExecutionStart = 0;
	int monopartAccessPartID = -1;

private:
	struct EventHandler : public LuaSmartRef
	{
		ByteString owner; // name of the mod
	};
	using EventHandlers = std::list<EventHandler>;
	std::vector<EventHandlers> gameControllerEventHandlers; // must come after luaState
	std::deque<EventHandlers::iterator *> currentEventHandlerIts;
	void EraseEventHandler(EventHandlers &list, EventHandlers::iterator it);

public:
	struct Mod
	{
		ByteString name;
		String title;
		bool loaded = false;
		String error;
		// What it added to the game, other than event handlers and components.
		std::set<int> elements;
		std::set<int> tools;
		std::set<int> changedElements;
		std::set<int> shortcuts;
		std::vector<LuaSmartRef> onUnload;
		LuaSmartRef save;
		LuaSmartRef load;
		bool loadPending = false; // there is data for it that it has not seen
	};

private:
	std::map<ByteString, Mod> mods; // must come after luaState
	ByteString loadingMod;

	void InitMods();
	void LoadMod(const ByteString &name);
	void UnloadMod(const ByteString &name);
	void CallForMod(lua_CFunction function, int argument);
	void AskForData(Mod &mod);
	void GiveData(Mod &mod);
	GameSave::ModData worldData; // also that of mods that are not loaded, so that saving does not lose it
	void RunModRequests();

public:
	std::vector<std::pair<ByteString, bool>> modRequests;
	std::map<int, LuaSmartRef> shortcuts; // by KeyAction; must come after luaState
	std::map<ByteString, int> formerElementIDs; // so that elements keep theirs when a mod is reloaded
	bool HasWorldData(const ByteString &name) const
	{
		return worldData.count(name);
	}
	Mod *CurrentMod(lua_State *L); // the one that is calling into the game, if any
	void NoteElementChange(lua_State *L, int id);

	void AddEventHandler(int eventType, int stackIndex);
	void RemoveEventHandler(int eventType, int stackIndex);
	std::unique_ptr<http::Request> scriptManagerDownload;
	int luaHookTimeout;

	std::map<LuaComponent *, LuaSmartRef> grabbedComponents; // must come after luaState
	std::map<LuaComponent *, ByteString> componentOwners;
	void RemoveComponent(LuaComponent *component);

	// Buttons that scripts draw themselves in the column on the right, since the last tick.
	std::vector<Rect<int>> drawnColumnButtons;
	static bool IsColumnButtonSize(Vec2<int> size)
	{
		return size.X >= 13 && size.X <= 18 && size.Y >= 13 && size.Y <= 18;
	}
	void MoveCoveredButtons();

	LuaScriptInterface(GameController *newGameController, GameModel *newGameModel);
	~LuaScriptInterface();

	char customCanMove[PT_NUM][PT_NUM];
	void InitCustomCanMove();

	// luaL_dostring semantics: 0: success; 1: failure, string on top of stack describes the failure
	int Autorun();

	void AssertInterfaceEvent()
	{
		if (!(eventTraits & eventTraitInterface))
		{
			luaL_error(L, "this functionality is restricted to interface events");
		}
	}

	void AssertToolEvent()
	{
		if (!(eventTraits & (eventTraitInterface | eventTraitTool)))
		{
			luaL_error(L, "this functionality is restricted to tool events");
		}
	}

	void AssertMutableSimEvent()
	{
		if (eventTraits & eventTraitConstSim)
		{
			luaL_error(L, "this functionality is restricted to mutable simulation events");
		}
	}

	void AssertMutableToolsEvent()
	{
		AssertInterfaceEvent();
		if (eventTraits & eventTraitConstTools)
		{
			luaL_error(L, "this functionality is restricted to mutable tool events");
		}
	}

	void AssertMonopartAccessEvent(int partID)
	{
		AssertMutableSimEvent();
		if ((eventTraits & eventTraitMonopartAccess) && monopartAccessPartID != partID)
		{
			if (partID == -1)
				luaL_error(L, "particle lifecycle and position management is restricted in this event");
			else
				luaL_error(L, "particle management is restricted to ID %i", monopartAccessPartID);
		}
	}

	friend class CommandInterface;
};

void tpt_lua_pushByteString(lua_State *L, const ByteString &str);
void tpt_lua_pushString(lua_State *L, const String &str);

// TODO: toByteStringView once we have a ByteStringView (or std::string_view, if we get rid of ByteString)
ByteString tpt_lua_toByteString(lua_State *L, int index);
String tpt_lua_toString(lua_State *L, int index, bool ignoreError = true);

// TODO: toByteStringView once we have a ByteStringView (or std::string_view, if we get rid of ByteString)
ByteString tpt_lua_checkByteString(lua_State *L, int index);
String tpt_lua_checkString(lua_State *L, int index, bool ignoreError = true);

// TODO: toByteStringView once we have a ByteStringView (or std::string_view, if we get rid of ByteString)
ByteString tpt_lua_optByteString(lua_State *L, int index, ByteString defaultValue = {});
String tpt_lua_optString(lua_State *L, int index, String defaultValue = {}, bool ignoreError = true);

int tpt_lua_loadstring(lua_State *L, const ByteString &str);

bool tpt_lua_equalsString(lua_State *L, int index, const char *data, size_t size);

// TODO: use std::literals::string_literals::operator""s if we get rid of ByteString
template<size_t N>
bool tpt_lua_equalsLiteral(lua_State *L, int index, const char (&lit)[N])
{
	return tpt_lua_equalsString(L, index, lit, N - 1U);
}

int tpt_lua_pcall(lua_State *L, int numArgs, int numResults, int errorFunc, EventTraits eventTraits);

namespace LuaMods
{
	void Open(lua_State *L);
}

// Turn a value into bytes and back. The first returns what is wrong if the value cannot be stored. The second leaves the
// stack alone and returns false if the data is damaged.
std::optional<String> PackModData(lua_State *L, int index, std::vector<unsigned char> &data);
bool UnpackModData(lua_State *L, std::span<const unsigned char> data);

namespace LuaHttp
{
	void Open(lua_State *L);
	void Tick(lua_State *L);
}

namespace LuaBz2
{
	void Open(lua_State *L);
}

namespace LuaElements
{
	void Open(lua_State *L);
	int Free(lua_State *L);
	int LoadDefault(lua_State *L);
}

namespace LuaEvent
{
	void Open(lua_State *L);
}

namespace LuaFileSystem
{
	void Open(lua_State *L);
}

namespace LuaGraphics
{
	void Open(lua_State *L);
}

namespace LuaInterface
{
	void Open(lua_State *L);
}

namespace LuaMisc
{
	void Open(lua_State *L);
	void Tick(lua_State *L);
}

namespace LuaPlatform
{
	void Open(lua_State *L);
}

namespace LuaRenderer
{
	void Open(lua_State *L);
}

namespace LuaSimulation
{
	void Open(lua_State *L);
}

namespace LuaSocket
{
	int GetTime(lua_State *L);
	int Sleep(lua_State *L);
	double Now();
	void Timeout(double timeout);
	void Open(lua_State *L);
	void OpenTCP(lua_State *L);
}

namespace LuaTools
{
	void Open(lua_State *L);
	int Free(lua_State *L);
	void SetToolIndex(lua_State *L, ByteString identifier, std::optional<int> index);
}

inline LuaScriptInterface *GetLSI()
{
	return static_cast<LuaScriptInterface *>(&CommandInterface::Ref());
}
