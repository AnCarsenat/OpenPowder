#include "Mods.h"
#include "LuaComponent.h"
#include "LuaScriptInterface.h"
#include "common/platform/Platform.h"
#include "gui/game/GameModel.h"
#include "gui/game/KeyBindings.h"
#include "gui/game/GameView.h"
#include "gui/interface/Component.h"
#include "prefs/GlobalPrefs.h"
#include "simulation/ElementClasses.h"
#include "simulation/Simulation.h"
#include "simulation/SimulationData.h"
#include <algorithm>

// Mods are scripts in the folder "mods": either mods/<name>.lua or mods/<name>/main.lua with whatever else they need
// next to it. Each has global variables of its own, and whatever it adds to the game is remembered as belonging to it,
// so that it can be removed again without a restart. See docs/mods.md.

constexpr auto modsFolder = "mods";
constexpr auto enabledPref = "Mods.Enabled";
constexpr auto acceptedPref = "Mods.AcceptedRisks";

using StringList = std::vector<ByteString>;

static StringList GetList(ByteString pref)
{
	return GlobalPrefs::Ref().Get(pref, StringList{});
}

static bool Contains(const StringList &list, const ByteString &item)
{
	return std::find(list.begin(), list.end(), item) != list.end();
}

static void SetInList(ByteString pref, const ByteString &item, bool present)
{
	auto list = GetList(pref);
	if (Contains(list, item) != present)
	{
		if (present)
		{
			list.push_back(item);
		}
		else
		{
			std::erase(list, item);
		}
		GlobalPrefs::Ref().Set(pref, list);
	}
}

static ByteString Folder(const ByteString &name)
{
	return ByteString::Build(modsFolder, "/", name);
}

static ByteString MainFile(const ByteString &name)
{
	auto inFolder = Folder(name) + "/main.lua";
	return Platform::FileExists(inFolder) ? inFolder : Folder(name) + ".lua";
}

static std::optional<ByteString> ReadText(const ByteString &path)
{
	std::vector<char> data;
	if (!Platform::FileExists(path) || !Platform::ReadFile(data, path))
	{
		return std::nullopt;
	}
	return ByteString(data.begin(), data.end());
}

static StringList FindMods()
{
	StringList names;
	for (auto &entry : Platform::DirectoryList(modsFolder))
	{
		if (entry.BeginsWith("."))
		{
			continue;
		}
		auto path = Folder(entry);
		auto name = entry;
		if (Platform::DirectoryExists(path))
		{
			if (!Platform::FileExists(path + "/main.lua"))
			{
				continue;
			}
		}
		else if (entry.EndsWith(".lua"))
		{
			name = entry.Substr(0, entry.size() - 4);
		}
		else
		{
			continue;
		}
		if (!Contains(names, name))
		{
			names.push_back(name);
		}
	}
	std::sort(names.begin(), names.end());
	return names;
}

static void FindFiles(const ByteString &folder, StringList &files, int depth = 0)
{
	for (auto &entry : Platform::DirectoryList(folder))
	{
		auto path = folder + "/" + entry;
		if (entry == "." || entry == "..")
		{
			continue;
		}
		if (Platform::DirectoryExists(path))
		{
			if (depth < 8)
			{
				FindFiles(path, files, depth + 1);
			}
		}
		else if (entry.EndsWith(".lua"))
		{
			files.push_back(path);
		}
	}
}

static std::vector<ModRisk> FindNewRisks(const ByteString &name)
{
	StringList files = { MainFile(name) };
	if (files[0].EndsWith("/main.lua"))
	{
		FindFiles(Folder(name), files);
	}
	auto accepted = GetList(acceptedPref);
	std::vector<ModRisk> risks;
	for (auto &file : files)
	{
		for (auto &risk : FindModRisks(ReadText(file).value_or("")))
		{
			auto known = std::any_of(risks.begin(), risks.end(), [&risk](auto &other) { return other.call == risk.call; });
			if (!known && !Contains(accepted, name + ": " + risk.call))
			{
				risks.push_back(risk);
			}
		}
	}
	return risks;
}

// Mods describe themselves in comments at the beginning, such as "-- Version: 1.0".
static void ReadDescription(ModInfo &info, const ByteString &source)
{
	std::pair<ByteString, String ModInfo::*> fields[] = {
		{ "name"       , &ModInfo::title       },
		{ "version"    , &ModInfo::version     },
		{ "description", &ModInfo::description },
	};
	for (auto &line : source.Substr(0, 2000).PartitionBy('\n'))
	{
		if (!line.BeginsWith("--"))
		{
			break;
		}
		auto trim = [](ByteString str) {
			while (str.size() && (str.front() == ' ' || str.front() == '-'))
			{
				str = str.Substr(1);
			}
			while (str.size() && (str.back() == ' ' || str.back() == '\r'))
			{
				str = str.Substr(0, str.size() - 1);
			}
			return str;
		};
		if (auto split = line.SplitBy(':'))
		{
			auto key = trim(split.Before()).ToLower();
			for (auto &[ name, field ] : fields)
			{
				if (key == name)
				{
					info.*field = trim(split.After()).FromUtf8();
				}
			}
		}
	}
}

// The name of the mod that a file belongs to, going by the name of the chunk.
static std::optional<ByteString> ModOfFile(ByteString path)
{
	auto prefix = ByteString(modsFolder) + "/";
	if (!path.BeginsWith(prefix))
	{
		return std::nullopt;
	}
	path = path.Substr(prefix.size());
	if (auto split = path.SplitBy('/'))
	{
		return split.Before();
	}
	auto end = path.find(".lua");
	return end == path.npos ? path : path.Substr(0, end);
}

LuaScriptInterface::Mod *LuaScriptInterface::CurrentMod(lua_State *L)
{
	auto find = [this](const ByteString &name) -> Mod * {
		auto it = mods.find(name);
		return it != mods.end() && it->second.loaded ? &it->second : nullptr;
	};
	// Whatever way the call took, the function of the mod that it began with is still there.
	lua_Debug ar;
	for (int level = 0; lua_getstack(L, level, &ar); level++)
	{
		if (lua_getinfo(L, "S", &ar) && ar.source && ar.source[0] == '@')
		{
			if (auto name = ModOfFile(ar.source + 1))
			{
				if (auto *mod = find(*name))
				{
					return mod;
				}
			}
		}
	}
	return find(loadingMod);
}

static void SetEnvironment(lua_State *L) // of the function below the top of the stack, which is the environment
{
#if LUA_VERSION_NUM >= 502
	if (!lua_setupvalue(L, -2, 1))
	{
		lua_pop(L, 1);
	}
#else
	lua_setfenv(L, -2);
#endif
}

static int LoadFile(lua_State *L, const ByteString &path, const ByteString &source)
{
	return luaL_loadbuffer(L, source.data(), source.size(), ("@" + path).c_str());
}

// Finds files next to the mod before those that the standard function finds. The upvalues are the folder and the
// environment of the mod, and what has been loaded already.
static int modRequire(lua_State *L)
{
	auto name = tpt_lua_checkByteString(L, 1);
	lua_settop(L, 1);
	lua_getfield(L, lua_upvalueindex(3), name.c_str());
	if (!lua_isnil(L, -1))
	{
		return 1;
	}
	lua_pop(L, 1);
	auto file = name;
	std::replace(file.begin(), file.end(), '.', '/');
	auto path = tpt_lua_toByteString(L, lua_upvalueindex(1)) + "/" + file + ".lua";
	auto source = ReadText(path);
	if (!source)
	{
		lua_getglobal(L, "require");
		lua_pushvalue(L, 1);
		lua_call(L, 1, 1);
		return 1;
	}
	if (LoadFile(L, path, *source))
	{
		return lua_error(L);
	}
	lua_pushvalue(L, lua_upvalueindex(2));
	SetEnvironment(L);
	lua_pushboolean(L, true); // for files that require each other
	lua_setfield(L, lua_upvalueindex(3), name.c_str());
	lua_pushvalue(L, 1);
	lua_call(L, 1, 1);
	if (lua_isnil(L, -1))
	{
		lua_pop(L, 1);
		lua_pushboolean(L, true);
	}
	lua_pushvalue(L, -1);
	lua_setfield(L, lua_upvalueindex(3), name.c_str());
	return 1;
}

void LuaScriptInterface::CallForMod(lua_CFunction function, int argument)
{
	lua_pushcfunction(L, function);
	lua_pushinteger(L, argument);
	if (tpt_lua_pcall(L, 1, 0, 0, eventTraitInterface))
	{
		Log(LogError, LuaGetError());
	}
}

void LuaScriptInterface::UnloadMod(const ByteString &name)
{
	auto it = mods.find(name);
	if (it == mods.end() || !it->second.loaded)
	{
		return;
	}
	auto &mod = it->second;
	AskForData(mod); // for when it is loaded again
	for (auto &function : mod.onUnload)
	{
		function.Push(L);
		if (tpt_lua_pcall(L, 0, 0, 0, eventTraitInterface))
		{
			Log(LogError, LuaGetError());
		}
	}
	mod.onUnload.clear();
	mod.loaded = false;

	for (auto &list : gameControllerEventHandlers)
	{
		for (auto handler = list.begin(); handler != list.end(); )
		{
			auto next = std::next(handler);
			if (handler->owner == name)
			{
				EraseEventHandler(list, handler);
			}
			handler = next;
		}
	}
	std::vector<LuaComponent *> components;
	for (auto &[ component, owner ] : componentOwners)
	{
		if (owner == name)
		{
			components.push_back(component);
		}
	}
	for (auto *component : components)
	{
		RemoveComponent(component);
	}
	for (auto tool : mod.tools)
	{
		if (tool < int(customTools.size()) && customTools[tool].valid)
		{
			CallForMod(LuaTools::Free, tool);
		}
	}
	for (auto action : mod.shortcuts)
	{
		shortcuts.erase(action);
		KeyBindings::Ref().Remove(KeyAction(action));
	}
	for (auto id : mod.elements)
	{
		if (SimulationData::CRef().IsElement(id))
		{
			CallForMod(LuaElements::Free, id);
		}
	}
	for (auto id : mod.changedElements)
	{
		CallForMod(LuaElements::LoadDefault, id);
		customElements[id] = {};
	}
	mod = {};
	lua_gc(L, LUA_GCCOLLECT, 0);
}

void LuaScriptInterface::LoadMod(const ByteString &name)
{
	auto &mod = mods[name];
	mod = {};
	auto path = MainFile(name);
	auto source = ReadText(path);
	if (!source)
	{
		mod.error = "Cannot read " + path.FromUtf8();
		return;
	}
	ModInfo info;
	info.title = name.FromUtf8();
	ReadDescription(info, *source);
	mod.name = name;
	mod.title = info.title;
	mod.loaded = true;
	auto fail = [this, &name] {
		auto error = LuaGetError();
		Log(LogError, error);
		UnloadMod(name);
		mods[name].error = error;
	};
	if (LoadFile(L, path, *source))
	{
		fail();
		return;
	}
	lua_newtable(L); // the environment: what is not found there is looked for among the global variables
	lua_newtable(L);
	lua_pushglobaltable(L);
	lua_setfield(L, -2, "__index");
	lua_setmetatable(L, -2);
	tpt_lua_pushByteString(L, Folder(name));
	lua_pushvalue(L, -2);
	lua_newtable(L);
	lua_pushcclosure(L, modRequire, 3);
	lua_setfield(L, -2, "require");
	SetEnvironment(L);
	tpt_lua_pushByteString(L, name);
	tpt_lua_pushByteString(L, Folder(name));
	loadingMod = name;
	auto failed = tpt_lua_pcall(L, 2, 0, 0, eventTraitInterface);
	loadingMod = "";
	if (failed)
	{
		fail();
	}
}

void LuaScriptInterface::InitMods()
{
	auto found = FindMods();
	for (auto &name : GetList(enabledPref))
	{
		if (!Contains(found, name))
		{
			continue;
		}
		if (FindNewRisks(name).size())
		{
			Log(LogNotice, "The mod " + name.FromUtf8() + " has changed and is not loaded until you confirm what it can do, see Mods in the settings");
			continue;
		}
		LoadMod(name);
	}
}

void CommandInterface::NoteError(const String &message)
{
	auto *lsi = static_cast<LuaScriptInterface *>(this);
	for (auto &[ name, mod ] : lsi->mods)
	{
		auto path = Folder(name).FromUtf8();
		if (message.BeginsWith(path + "/") || message.BeginsWith(path + ".lua:"))
		{
			mod.error = message;
		}
	}
}

void LuaScriptInterface::NoteElementChange(lua_State *L, int id)
{
	auto &builtinElements = GetElements();
	if (id >= 0 && id < int(builtinElements.size()) && builtinElements[id].Enabled)
	{
		if (auto *mod = CurrentMod(L))
		{
			mod->changedElements.insert(id);
		}
	}
}

void LuaScriptInterface::RunModRequests()
{
	auto requests = std::move(modRequests);
	modRequests.clear();
	for (auto &[ name, enabled ] : requests)
	{
		if (enabled)
		{
			StartMod(name, false);
		}
		else
		{
			StopMod(name);
		}
	}
	for (auto &[ name, mod ] : mods)
	{
		if (mod.loadPending)
		{
			GiveData(mod);
		}
	}
}

void LuaScriptInterface::AskForData(Mod &mod)
{
	if (!mod.save)
	{
		return;
	}
	mod.save.Push(L);
	if (tpt_lua_pcall(L, 0, 1, 0, eventTraitInterface))
	{
		Log(LogError, LuaGetError());
		return; // what was there before is better than nothing
	}
	if (lua_isnil(L, -1))
	{
		worldData.erase(mod.name);
	}
	else
	{
		std::vector<unsigned char> data;
		if (auto error = PackModData(L, lua_gettop(L), data))
		{
			mod.error = "Not saved: " + *error;
			Log(LogNotice, mod.title + ": " + mod.error);
		}
		else
		{
			worldData[mod.name] = data;
		}
	}
	lua_pop(L, 1);
}

void LuaScriptInterface::GiveData(Mod &mod)
{
	mod.loadPending = false;
	if (!mod.load)
	{
		return;
	}
	mod.load.Push(L);
	auto it = worldData.find(mod.name);
	if (it == worldData.end())
	{
		lua_pushnil(L);
	}
	else if (!UnpackModData(L, it->second))
	{
		Log(LogNotice, mod.title + ": the data in this save is damaged");
		lua_pushnil(L);
	}
	if (tpt_lua_pcall(L, 1, 0, 0, eventTraitInterface))
	{
		Log(LogError, LuaGetError());
	}
}

void CommandInterface::CollectModData(GameSave::ModData &data)
{
	auto *lsi = static_cast<LuaScriptInterface *>(this);
	for (auto &[ name, mod ] : lsi->mods)
	{
		if (mod.loaded)
		{
			lsi->AskForData(mod);
		}
	}
	data = lsi->worldData;
}

void CommandInterface::ApplyModData(const GameSave::ModData &data)
{
	auto *lsi = static_cast<LuaScriptInterface *>(this);
	lsi->worldData = data;
	for (auto &[ name, mod ] : lsi->mods)
	{
		if (mod.loaded)
		{
			lsi->GiveData(mod);
		}
	}
}

// Particles of elements that are gone would stay around without doing anything.
static void RemoveLostParticles(Simulation *sim, const std::set<int> &elements)
{
	for (auto id : elements)
	{
		if (SimulationData::CRef().IsElement(id))
		{
			continue;
		}
		for (int i = 0; i < sim->parts.active; i++)
		{
			if (sim->parts[i].type == id)
			{
				sim->kill_part(i);
			}
		}
	}
}

std::vector<ModInfo> CommandInterface::GetMods()
{
	auto *lsi = static_cast<LuaScriptInterface *>(this);
	std::vector<ModInfo> infos;
	auto enabled = GetList(enabledPref);
	for (auto &name : FindMods())
	{
		ModInfo info;
		info.name = name;
		info.title = name.FromUtf8();
		ReadDescription(info, ReadText(MainFile(name)).value_or(""));
		info.enabled = Contains(enabled, name);
		if (auto it = lsi->mods.find(name); it != lsi->mods.end())
		{
			info.loaded = it->second.loaded;
			info.error = it->second.error;
		}
		if (info.enabled && !info.loaded)
		{
			info.newRisks = FindNewRisks(name);
		}
		infos.push_back(info);
	}
	return infos;
}

std::vector<ModRisk> CommandInterface::StartMod(ByteString name, bool acceptRisks)
{
	auto *lsi = static_cast<LuaScriptInterface *>(this);
	if (!Contains(FindMods(), name))
	{
		return {};
	}
	Prefs::DeferWrite dw(GlobalPrefs::Ref());
	auto risks = FindNewRisks(name);
	if (risks.size() && !acceptRisks)
	{
		return risks;
	}
	for (auto &risk : risks)
	{
		SetInList(acceptedPref, name + ": " + risk.call, true);
	}
	SetInList(enabledPref, name, true);
	auto oldElements = lsi->mods[name].elements;
	lsi->UnloadMod(name);
	lsi->LoadMod(name);
	RemoveLostParticles(lsi->sim, oldElements);
	return {};
}

void CommandInterface::StopMod(ByteString name)
{
	auto *lsi = static_cast<LuaScriptInterface *>(this);
	SetInList(enabledPref, name, false);
	auto elements = lsi->mods[name].elements;
	lsi->UnloadMod(name);
	lsi->mods.erase(name);
	RemoveLostParticles(lsi->sim, elements);
}

void CommandInterface::RunShortcut(int action)
{
	auto *lsi = static_cast<LuaScriptInterface *>(this);
	auto it = lsi->shortcuts.find(action);
	if (it == lsi->shortcuts.end())
	{
		return;
	}
	it->second.Push(lsi->L);
	if (tpt_lua_pcall(lsi->L, 0, 0, 0, eventTraitInterface))
	{
		Log(LogError, LuaGetError());
	}
}

static void PushRisks(lua_State *L, const std::vector<ModRisk> &risks)
{
	lua_newtable(L);
	for (int i = 0; i < int(risks.size()); i++)
	{
		tpt_lua_pushString(L, risks[i].call.FromUtf8() + ": " + risks[i].reason);
		lua_rawseti(L, -2, i + 1);
	}
}

static int list(lua_State *L)
{
	auto infos = GetLSI()->GetMods();
	lua_newtable(L);
	for (int i = 0; i < int(infos.size()); i++)
	{
		auto &info = infos[i];
		lua_newtable(L);
		tpt_lua_pushByteString(L, info.name);
		lua_setfield(L, -2, "name");
		tpt_lua_pushString(L, info.title);
		lua_setfield(L, -2, "title");
		tpt_lua_pushString(L, info.version);
		lua_setfield(L, -2, "version");
		tpt_lua_pushString(L, info.description);
		lua_setfield(L, -2, "description");
		lua_pushboolean(L, info.enabled);
		lua_setfield(L, -2, "enabled");
		lua_pushboolean(L, info.loaded);
		lua_setfield(L, -2, "loaded");
		if (info.error.size())
		{
			tpt_lua_pushString(L, info.error);
			lua_setfield(L, -2, "error");
		}
		lua_rawseti(L, -2, i + 1);
	}
	return 1;
}

// These wait for the next frame, because functions of the mod may be running right now.
static int request(lua_State *L, bool enabled)
{
	auto *lsi = GetLSI();
	lsi->AssertInterfaceEvent();
	auto name = tpt_lua_checkByteString(L, 1);
	if (!Contains(FindMods(), name))
	{
		return luaL_error(L, "There is no mod called %s", name.c_str());
	}
	if (enabled)
	{
		auto risks = FindNewRisks(name);
		if (risks.size())
		{
			lua_pushboolean(L, false);
			PushRisks(L, risks);
			return 2; // only the user can accept these, in the settings
		}
	}
	lsi->modRequests.push_back({ name, enabled });
	lua_pushboolean(L, true);
	return 1;
}

static int start(lua_State *L)
{
	return request(L, true);
}

static int stop(lua_State *L)
{
	return request(L, false);
}

static int check(lua_State *L)
{
	PushRisks(L, FindModRisks(tpt_lua_checkByteString(L, 1)));
	return 1;
}

static int onUnload(lua_State *L)
{
	luaL_checktype(L, 1, LUA_TFUNCTION);
	auto *mod = GetLSI()->CurrentMod(L);
	if (!mod)
	{
		return luaL_error(L, "only mods can be unloaded");
	}
	mod->onUnload.emplace_back().Assign(L, 1);
	return 0;
}

static int shortcut(lua_State *L)
{
	auto *lsi = GetLSI();
	lsi->AssertInterfaceEvent();
	auto id = tpt_lua_checkByteString(L, 1);
	auto description = tpt_lua_checkString(L, 2);
	auto keys = tpt_lua_optByteString(L, 3);
	luaL_checktype(L, 4, LUA_TFUNCTION);
	KeyBindings::ActionInfo info;
	if (keys.size())
	{
		auto chord = KeyChord::Parse(keys);
		if (!chord)
		{
			return luaL_error(L, "There is no key called %s", keys.c_str());
		}
		info.defaults.push_back(*chord);
	}
	auto *mod = lsi->CurrentMod(L);
	info.id = ByteString::Build("Mod_", mod ? mod->name : ByteString(""), "_", id);
	std::replace(info.id.begin(), info.id.end(), '.', '_'); // this would separate levels in the preferences
	info.description = (mod ? mod->title : String("Script")) + ": " + description;
	info.context = keyContextGame;

	auto &keyBindings = KeyBindings::Ref();
	for (auto &[ action, function ] : lsi->shortcuts)
	{
		if (KeyBindings::GetInfo(KeyAction(action)).id == info.id)
		{
			return luaL_error(L, "There is a shortcut called %s already", id.c_str());
		}
	}
	auto action = keyBindings.Add(info);
	lsi->shortcuts[action].Assign(L, 4);
	if (mod)
	{
		mod->shortcuts.insert(action);
	}
	for (auto &chord : info.defaults)
	{
		if (auto other = keyBindings.TakenBy(action, chord); other && keyBindings.Get(action).empty())
		{
			lsi->Log(CommandInterface::LogNotice, info.description + ": " + KeyBindings::ChordName(action, chord) + " is taken by " + KeyBindings::GetInfo(*other).description + ", choose a key in the settings");
		}
	}
	return 0;
}

static int saveData(lua_State *L)
{
	auto *lsi = GetLSI();
	lsi->AssertInterfaceEvent();
	luaL_checktype(L, 1, LUA_TFUNCTION);
	luaL_checktype(L, 2, LUA_TFUNCTION);
	auto *mod = lsi->CurrentMod(L);
	if (!mod)
	{
		return luaL_error(L, "only mods can keep data in saves");
	}
	mod->save.Assign(L, 1);
	mod->load.Assign(L, 2);
	mod->loadPending = lsi->HasWorldData(mod->name);
	return 0;
}

void LuaMods::Open(lua_State *L)
{
	static const luaL_Reg reg[] = {
#define LFUNC(v) { #v, v }
		LFUNC(list),
		LFUNC(start),
		LFUNC(stop),
		LFUNC(check),
		LFUNC(onUnload),
		LFUNC(shortcut),
		LFUNC(saveData),
#undef LFUNC
		{ "reload", start },
		{ nullptr, nullptr }
	};
	lua_newtable(L);
	luaL_register(L, nullptr, reg);
	lua_setglobal(L, "mods");
}
