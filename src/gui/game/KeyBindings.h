#pragma once
#include "common/ExplicitSingleton.h"
#include "common/String.h"
#include <map>
#include <optional>
#include <vector>

// Everything that can be done with a key press in the main window. The order is the order of the
// table in KeyBindings.cpp, which is also the order in which they are listed in the settings.
enum KeyAction : int // those of scripts begin at keyActionMax, see KeyBindings::Add
{
	keyActionPause,
	keyActionFrameStep,
	keyActionReloadSimulation,
	keyActionUndo,
	keyActionRedo,
	keyActionCopy,
	keyActionCut,
	keyActionPaste,
	keyActionStampSelection,
	keyActionLastStamp,
	keyActionStampLibrary,
	keyActionPasteRotate,
	keyActionPasteMirrorHorizontal,
	keyActionPasteMirrorVertical,
	keyActionPasteUp,
	keyActionPasteDown,
	keyActionPasteLeft,
	keyActionPasteRight,

	keyActionBrushShape,
	keyActionBrushGrow,
	keyActionBrushShrink,
	keyActionBrushGrowFine,
	keyActionBrushShrinkFine,
	keyActionReplaceMode,
	keyActionSpecificDelete,
	keyActionElementSearch,
	keyActionPropertyToolLeft,
	keyActionPropertyToolRight,
	keyActionDecorationMenu,
	keyActionToggleDecorations,

	keyActionGravityMode,
	keyActionNewtonianGravity,
	keyActionAirMode,
	keyActionEdgeMode,
	keyActionAmbientHeat,
	keyActionResetAmbientHeat,
	keyActionResetAir,
	keyActionInvertAir,
	keyActionResetSpark,

	keyActionZoomIn,
	keyActionZoomOut,
	keyActionZoomReset,
	keyActionViewLeft,
	keyActionViewRight,
	keyActionViewUp,
	keyActionViewDown,
	keyActionFitWorld,
	keyActionZoomWindow,
	keyActionHud,
	keyActionDebugHud,
	keyActionGridGrow,
	keyActionGridShrink,
	keyActionGravityGrid,
	keyActionFindElement,
	keyActionHelp,
	keyActionConsole,
	keyActionScreenshot,
	keyActionFullscreen,
	keyActionInstall,
	keyActionQuit,

	keyActionPlayer1Left,
	keyActionPlayer1Right,
	keyActionPlayer1Jump,
	keyActionPlayer1Use,
	keyActionPlayer2Left,
	keyActionPlayer2Right,
	keyActionPlayer2Jump,
	keyActionPlayer2Use,

	keyActionMax,
};

// The same keys can be bound to different actions in different contexts.
enum KeyContext
{
	keyContextGame,
	keyContextPaste, // takes precedence over keyContextGame while pasting
	keyContextPlayers, // compared by position rather than by what is printed on the key; ignores modifiers
};

struct KeyChord
{
	int scan = 0; // shortcut scancode, see KeyboardLayout.h, or plain scancode in keyContextPlayers
	bool ctrl = false;
	bool shift = false;
	bool alt = false;

	bool operator ==(const KeyChord &) const = default;

	// Layout-independent, for storage.
	ByteString Serialize() const;
	static std::optional<KeyChord> Parse(ByteString str);
};

class KeyBindings : public ExplicitSingleton<KeyBindings>
{
public:
	static constexpr int maxChords = 3;
	using Chords = std::vector<KeyChord>;

	struct ActionInfo
	{
		ByteString id; // used in powder.pref, do not change
		String description;
		KeyContext context;
		Chords defaults;
	};

private:
	std::map<KeyAction, Chords> bindings;
	std::map<KeyAction, ActionInfo> added;
	int nextAdded = keyActionMax;

	void Save(KeyAction action);
	Chords WithoutTaken(KeyAction action, const Chords &chords) const;

public:
	KeyBindings();

	static const ActionInfo &GetInfo(KeyAction action);
	static bool IsModifier(int scan);

	const Chords &Get(KeyAction action) const
	{
		return bindings.at(action);
	}

	// All actions, in the order in which they are listed in the settings.
	std::vector<KeyAction> GetActions() const;

	// For actions of scripts. Keys that already do something else are not taken away from that.
	KeyAction Add(ActionInfo info);
	void Remove(KeyAction action);

	// The action that the chord is bound to in the context of this action, if that is a different one.
	std::optional<KeyAction> TakenBy(KeyAction action, KeyChord chord) const;

	// Takes the chord away from the action that has it in the same context, if any, and returns that action.
	std::optional<KeyAction> Bind(KeyAction action, int index, KeyChord chord);
	void Unbind(KeyAction action, int index);
	void ResetAll();

	// Modifiers that are held but not bound to anything are ignored: if only F and Ctrl+F are bound,
	// Shift+F does the same as F and Ctrl+Shift+F does the same as Ctrl+F.
	std::optional<KeyAction> Find(KeyContext context, int key, int scan, bool shift, bool ctrl, bool alt) const;

	static String ChordName(KeyAction action, KeyChord chord);

	// The first chord bound to the action, for use in help texts.
	String Name(KeyAction action) const;

	// The text with the name of the shortcut after it, if there is one. For tooltips.
	String Describe(String text, KeyAction action) const;
};
