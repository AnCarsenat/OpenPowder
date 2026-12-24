#pragma once
#include "common/String.h"

namespace ui
{
	// SDL scancodes identify the position of a key, not what is printed on it, and are named after
	// the US layout: the key that types 'z' on an AZERTY keyboard has the scancode SDL_SCANCODE_W.
	//
	// Shortcuts are compared against "shortcut scancodes" instead, as returned by ShortcutScancode.
	// If Engine::ShortcutsFollowLayout is true, the key that types a character that is also on the
	// US layout is given the scancode this character has there, so that Ctrl+Z is always the key
	// with Z on it. Keys that type anything else, and the number row, keep their positions, so that
	// every shortcut remains reachable. If it is false, all keys keep their positions.
	int ShortcutScancode(int key, int scan);

	// The digit on the number row key with this scancode, or -1. Works on layouts on which
	// digits are only accessible with shift, such as AZERTY.
	int NumberRowDigit(int scan);

	// What is printed on the key in the given position.
	String KeyName(int scan);

	// What is printed on the key that has the given shortcut scancode, according to the
	// keyboard layout currently in use.
	String ShortcutKeyName(int shortcutScan);
}
