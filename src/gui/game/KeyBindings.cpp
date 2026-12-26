#include "KeyBindings.h"
#include "gui/interface/KeyboardLayout.h"
#include "prefs/GlobalPrefs.h"
#include <SDL.h>
#include <algorithm>
#include <array>
#include <iterator>

namespace
{
	KeyChord Key(int scan)
	{
		return { scan };
	}

	KeyChord Ctrl(KeyChord chord)
	{
		chord.ctrl = true;
		return chord;
	}

	KeyChord Shift(KeyChord chord)
	{
		chord.shift = true;
		return chord;
	}

	KeyChord Alt(KeyChord chord)
	{
		chord.alt = true;
		return chord;
	}

	const std::array<KeyBindings::ActionInfo, keyActionMax> &Infos()
	{
		static const std::array<KeyBindings::ActionInfo, keyActionMax> infos = {{
			{ "Pause"                , "Pause"                           , keyContextGame , { Key(SDL_SCANCODE_SPACE) } },
			{ "FrameStep"            , "Step to next frame"              , keyContextGame , { Key(SDL_SCANCODE_F) } },
			{ "ReloadSimulation"     , "Reload simulation"               , keyContextGame , { Key(SDL_SCANCODE_F5), Ctrl(Key(SDL_SCANCODE_R)) } },
			{ "Undo"                 , "Undo"                            , keyContextGame , { Ctrl(Key(SDL_SCANCODE_Z)) } },
			{ "Redo"                 , "Redo"                            , keyContextGame , { Ctrl(Key(SDL_SCANCODE_Y)), Ctrl(Shift(Key(SDL_SCANCODE_Z))) } },
			{ "Copy"                 , "Copy"                            , keyContextGame , { Ctrl(Key(SDL_SCANCODE_C)) } },
			{ "Cut"                  , "Cut"                             , keyContextGame , { Ctrl(Key(SDL_SCANCODE_X)) } },
			{ "Paste"                , "Paste"                           , keyContextGame , { Ctrl(Key(SDL_SCANCODE_V)) } },
			{ "StampSelection"       , "Save stamp"                      , keyContextGame , { Key(SDL_SCANCODE_S) } },
			{ "LastStamp"            , "Load last saved stamp"           , keyContextGame , { Key(SDL_SCANCODE_L) } },
			{ "StampLibrary"         , "Stamp library"                   , keyContextGame , { Key(SDL_SCANCODE_K) } },
			{ "PasteRotate"          , "While pasting: rotate"           , keyContextPaste, { Key(SDL_SCANCODE_R) } },
			{ "PasteMirrorHorizontal", "While pasting: mirror horizontally", keyContextPaste, { Shift(Key(SDL_SCANCODE_R)) } },
			{ "PasteMirrorVertical"  , "While pasting: mirror vertically", keyContextPaste, { Ctrl(Shift(Key(SDL_SCANCODE_R))) } },
			{ "PasteUp"              , "While pasting: move up"          , keyContextPaste, { Key(SDL_SCANCODE_UP) } },
			{ "PasteDown"            , "While pasting: move down"        , keyContextPaste, { Key(SDL_SCANCODE_DOWN) } },
			{ "PasteLeft"            , "While pasting: move left"        , keyContextPaste, { Key(SDL_SCANCODE_LEFT) } },
			{ "PasteRight"           , "While pasting: move right"       , keyContextPaste, { Key(SDL_SCANCODE_RIGHT) } },

			{ "BrushShape"           , "Change brush shape"              , keyContextGame , { Key(SDL_SCANCODE_TAB) } },
			{ "BrushGrow"            , "Increase brush size"             , keyContextGame , { Key(SDL_SCANCODE_RIGHTBRACKET) } },
			{ "BrushShrink"          , "Decrease brush size"             , keyContextGame , { Key(SDL_SCANCODE_LEFTBRACKET) } },
			{ "BrushGrowFine"        , "Increase brush size by 1"        , keyContextGame , { Alt(Key(SDL_SCANCODE_RIGHTBRACKET)) } },
			{ "BrushShrinkFine"      , "Decrease brush size by 1"        , keyContextGame , { Alt(Key(SDL_SCANCODE_LEFTBRACKET)) } },
			{ "ReplaceMode"          , "Toggle replace mode"             , keyContextGame , { Key(SDL_SCANCODE_SEMICOLON), Key(SDL_SCANCODE_INSERT) } },
			{ "SpecificDelete"       , "Toggle specific delete mode"     , keyContextGame , { Key(SDL_SCANCODE_DELETE), Ctrl(Key(SDL_SCANCODE_SEMICOLON)), Ctrl(Key(SDL_SCANCODE_INSERT)) } },
			{ "ElementSearch"        , "Element search"                  , keyContextGame , { Key(SDL_SCANCODE_E) } },
			{ "PropertyToolLeft"     , "Property tool, left button"      , keyContextGame , { Ctrl(Key(SDL_SCANCODE_P)), Ctrl(Key(SDL_SCANCODE_F2)) } },
			{ "PropertyToolRight"    , "Property tool, right button"     , keyContextGame , { Ctrl(Shift(Key(SDL_SCANCODE_P))), Ctrl(Shift(Key(SDL_SCANCODE_F2))) } },
			{ "DecorationMenu"       , "Decoration menu"                 , keyContextGame , { Key(SDL_SCANCODE_B) } },
			{ "ToggleDecorations"    , "Toggle decorations"              , keyContextGame , { Ctrl(Key(SDL_SCANCODE_B)) } },

			{ "GravityMode"          , "Cycle gravity modes"             , keyContextGame , { Key(SDL_SCANCODE_W) } },
			{ "NewtonianGravity"     , "Toggle Newtonian gravity"        , keyContextGame , { Key(SDL_SCANCODE_N) } },
			{ "AirMode"              , "Cycle air modes"                 , keyContextGame , { Key(SDL_SCANCODE_Y) } },
			{ "EdgeMode"             , "Cycle edge modes"                , keyContextGame , { Ctrl(Key(SDL_SCANCODE_E)) } },
			{ "AmbientHeat"          , "Toggle ambient heat"             , keyContextGame , { Key(SDL_SCANCODE_U) } },
			{ "ResetAmbientHeat"     , "Reset ambient heat"              , keyContextGame , { Ctrl(Key(SDL_SCANCODE_U)) } },
			{ "ResetAir"             , "Reset pressure and velocity"     , keyContextGame , { Key(SDL_SCANCODE_EQUALS) } },
			{ "InvertAir"            , "Invert pressure and velocity"    , keyContextGame , { Key(SDL_SCANCODE_I) } },
			{ "ResetSpark"           , "Reset electricity"               , keyContextGame , { Ctrl(Key(SDL_SCANCODE_EQUALS)) } },

			{ "ZoomIn"               , "Zoom in"                         , keyContextGame , { Key(SDL_SCANCODE_PAGEUP) } },
			{ "ZoomOut"              , "Zoom out"                        , keyContextGame , { Key(SDL_SCANCODE_PAGEDOWN) } },
			{ "ZoomReset"            , "Reset zoom"                      , keyContextGame , { Key(SDL_SCANCODE_HOME) } },
			{ "ViewLeft"             , "Move view left"                  , keyContextGame , { Ctrl(Key(SDL_SCANCODE_LEFT)) } },
			{ "ViewRight"            , "Move view right"                 , keyContextGame , { Ctrl(Key(SDL_SCANCODE_RIGHT)) } },
			{ "ViewUp"               , "Move view up"                    , keyContextGame , { Ctrl(Key(SDL_SCANCODE_UP)) } },
			{ "ViewDown"             , "Move view down"                  , keyContextGame , { Ctrl(Key(SDL_SCANCODE_DOWN)) } },
			{ "FitWorld"             , "Fit world to contents"           , keyContextGame , { Ctrl(Key(SDL_SCANCODE_HOME)) } },
			{ "ZoomWindow"           , "Zoom window"                     , keyContextGame , { Key(SDL_SCANCODE_Z) } },
			{ "Hud"                  , "Toggle HUD"                      , keyContextGame , { Key(SDL_SCANCODE_H) } },
			{ "DebugHud"             , "Toggle debug mode"               , keyContextGame , { Key(SDL_SCANCODE_D), Key(SDL_SCANCODE_F3) } },
			{ "GridGrow"             , "Increase grid size"              , keyContextGame , { Key(SDL_SCANCODE_G) } },
			{ "GridShrink"           , "Decrease grid size"              , keyContextGame , { Shift(Key(SDL_SCANCODE_G)) } },
			{ "GravityGrid"          , "Toggle gravity grid"             , keyContextGame , { Ctrl(Key(SDL_SCANCODE_G)) } },
			{ "FindElement"          , "Highlight selected element"      , keyContextGame , { Ctrl(Key(SDL_SCANCODE_F)) } },
			{ "Help"                 , "Show help"                       , keyContextGame , { Key(SDL_SCANCODE_F1), Ctrl(Key(SDL_SCANCODE_H)) } },
			{ "Console"              , "Open console"                    , keyContextGame , { Key(SDL_SCANCODE_GRAVE) } },
			{ "Screenshot"           , "Save screenshot"                 , keyContextGame , { Key(SDL_SCANCODE_P), Key(SDL_SCANCODE_F2) } },
			{ "Fullscreen"           , "Toggle fullscreen"               , keyContextGame , { Key(SDL_SCANCODE_F11) } },
			{ "Install"              , "Associate save files with the game", keyContextGame , { Ctrl(Key(SDL_SCANCODE_I)) } },
			{ "Quit"                 , "Quit"                            , keyContextGame , { Key(SDL_SCANCODE_ESCAPE), Key(SDL_SCANCODE_Q) } },

			{ "Player1Left"          , "Player 1: left"                  , keyContextPlayers, { Key(SDL_SCANCODE_LEFT) } },
			{ "Player1Right"         , "Player 1: right"                 , keyContextPlayers, { Key(SDL_SCANCODE_RIGHT) } },
			{ "Player1Jump"          , "Player 1: jump"                  , keyContextPlayers, { Key(SDL_SCANCODE_UP) } },
			{ "Player1Use"           , "Player 1: use element"           , keyContextPlayers, { Key(SDL_SCANCODE_DOWN) } },
			{ "Player2Left"          , "Player 2: left"                  , keyContextPlayers, { Key(SDL_SCANCODE_A) } },
			{ "Player2Right"         , "Player 2: right"                 , keyContextPlayers, { Key(SDL_SCANCODE_D) } },
			{ "Player2Jump"          , "Player 2: jump"                  , keyContextPlayers, { Key(SDL_SCANCODE_W) } },
			{ "Player2Use"           , "Player 2: use element"           , keyContextPlayers, { Key(SDL_SCANCODE_S) } },
		}};
		return infos;
	}

	ByteString PrefPath(KeyAction action)
	{
		return "KeyBindings." + KeyBindings::GetInfo(action).id;
	}
}

ByteString KeyChord::Serialize() const
{
	ByteStringBuilder sb;
	if (ctrl)
	{
		sb << "Ctrl+";
	}
	if (shift)
	{
		sb << "Shift+";
	}
	if (alt)
	{
		sb << "Alt+";
	}
	ByteString name = SDL_GetScancodeName(SDL_Scancode(scan));
	if (name.size())
	{
		sb << name;
	}
	else
	{
		sb << "#" << scan;
	}
	return sb.Build();
}

std::optional<KeyChord> KeyChord::Parse(ByteString str)
{
	KeyChord chord;
	auto takePrefix = [&str](ByteString prefix) {
		if (str.BeginsWith(prefix))
		{
			str = str.Substr(prefix.size());
			return true;
		}
		return false;
	};
	while (true)
	{
		if      (takePrefix("Ctrl+" )) chord.ctrl  = true;
		else if (takePrefix("Shift+")) chord.shift = true;
		else if (takePrefix("Alt+"  )) chord.alt   = true;
		else break;
	}
	if (takePrefix("#"))
	{
		chord.scan = str.ToNumber<int>(true);
	}
	else
	{
		chord.scan = SDL_GetScancodeFromName(str.c_str());
	}
	if (chord.scan <= SDL_SCANCODE_UNKNOWN || chord.scan >= SDL_NUM_SCANCODES)
	{
		return std::nullopt;
	}
	return chord;
}

static std::optional<KeyBindings::Chords> GetStored(KeyAction action)
{
	auto stored = GlobalPrefs::Ref().Get<std::vector<ByteString>>(PrefPath(action));
	if (!stored)
	{
		return std::nullopt;
	}
	KeyBindings::Chords chords;
	for (auto &str : *stored)
	{
		auto chord = KeyChord::Parse(str);
		if (chord && int(chords.size()) < KeyBindings::maxChords)
		{
			chords.push_back(*chord);
		}
	}
	return chords;
}

KeyBindings::KeyBindings()
{
	for (int i = 0; i < keyActionMax; ++i)
	{
		auto action = KeyAction(i);
		bindings[action] = GetStored(action).value_or(GetInfo(action).defaults);
	}
}

std::vector<KeyAction> KeyBindings::GetActions() const
{
	std::vector<KeyAction> actions;
	for (auto &[ action, chords ] : bindings)
	{
		actions.push_back(action);
	}
	return actions;
}

std::optional<KeyAction> KeyBindings::TakenBy(KeyAction action, KeyChord chord) const
{
	for (auto &[ other, chords ] : bindings)
	{
		if (other != action && GetInfo(other).context == GetInfo(action).context && std::find(chords.begin(), chords.end(), chord) != chords.end())
		{
			return other;
		}
	}
	return std::nullopt;
}

KeyBindings::Chords KeyBindings::WithoutTaken(KeyAction action, const Chords &chords) const
{
	Chords free;
	std::copy_if(chords.begin(), chords.end(), std::back_inserter(free), [this, action](auto &chord) {
		return !TakenBy(action, chord);
	});
	return free;
}

KeyAction KeyBindings::Add(ActionInfo info)
{
	auto action = KeyAction(nextAdded++);
	added[action] = info;
	bindings[action] = WithoutTaken(action, GetStored(action).value_or(info.defaults));
	return action;
}

void KeyBindings::Remove(KeyAction action)
{
	added.erase(action);
	bindings.erase(action);
}

const KeyBindings::ActionInfo &KeyBindings::GetInfo(KeyAction action)
{
	return action < keyActionMax ? Infos()[action] : Ref().added.at(action);
}

bool KeyBindings::IsModifier(int scan)
{
	return scan >= SDL_SCANCODE_LCTRL && scan <= SDL_SCANCODE_RGUI;
}

void KeyBindings::Save(KeyAction action)
{
	auto &prefs = GlobalPrefs::Ref();
	if (bindings[action] == GetInfo(action).defaults)
	{
		prefs.Clear(PrefPath(action));
		return;
	}
	std::vector<ByteString> strs;
	for (auto &chord : bindings[action])
	{
		strs.push_back(chord.Serialize());
	}
	prefs.Set(PrefPath(action), strs);
}

std::optional<KeyAction> KeyBindings::Bind(KeyAction action, int index, KeyChord chord)
{
	Prefs::DeferWrite dw(GlobalPrefs::Ref());
	auto &chords = bindings[action];
	if (index < int(chords.size()))
	{
		chords.erase(chords.begin() + index);
	}
	std::erase(chords, chord);
	auto takenFrom = TakenBy(action, chord);
	if (takenFrom)
	{
		std::erase(bindings[*takenFrom], chord);
		Save(*takenFrom);
	}
	chords.insert(chords.begin() + std::min(index, int(chords.size())), chord);
	Save(action);
	return takenFrom;
}

void KeyBindings::Unbind(KeyAction action, int index)
{
	auto &chords = bindings[action];
	if (index < int(chords.size()))
	{
		chords.erase(chords.begin() + index);
		Save(action);
	}
}

void KeyBindings::ResetAll()
{
	Prefs::DeferWrite dw(GlobalPrefs::Ref());
	for (auto &[ action, chords ] : bindings)
	{
		chords = GetInfo(action).defaults;
		Save(action);
	}
	for (auto &[ action, info ] : added)
	{
		bindings[action] = WithoutTaken(action, info.defaults);
	}
}

std::optional<KeyAction> KeyBindings::Find(KeyContext context, int key, int scan, bool shift, bool ctrl, bool alt) const
{
	if (context != keyContextPlayers)
	{
		scan = ui::ShortcutScancode(key, scan);
	}
	std::optional<KeyAction> best;
	int bestScore = -1;
	for (auto &[ action, chords ] : bindings)
	{
		if (GetInfo(action).context != context)
		{
			continue;
		}
		for (auto &chord : chords)
		{
			if (chord.scan != scan || (chord.ctrl && !ctrl) || (chord.shift && !shift) || (chord.alt && !alt))
			{
				continue;
			}
			auto score = (chord.ctrl ? 4 : 0) + (chord.shift ? 2 : 0) + (chord.alt ? 1 : 0);
			if (score > bestScore)
			{
				best = action;
				bestScore = score;
			}
		}
	}
	return best;
}

String KeyBindings::ChordName(KeyAction action, KeyChord chord)
{
	StringBuilder sb;
	if (chord.ctrl)
	{
		sb << "Ctrl+";
	}
	if (chord.shift)
	{
		sb << "Shift+";
	}
	if (chord.alt)
	{
		sb << "Alt+";
	}
	sb << (GetInfo(action).context == keyContextPlayers ? ui::KeyName(chord.scan) : ui::ShortcutKeyName(chord.scan));
	return sb.Build();
}

String KeyBindings::Name(KeyAction action) const
{
	auto &chords = Get(action);
	if (chords.empty())
	{
		return "(not bound)";
	}
	return ChordName(action, chords[0]);
}

String KeyBindings::Describe(String text, KeyAction action) const
{
	return Get(action).empty() ? text : text + " \bg(" + Name(action) + ")";
}
