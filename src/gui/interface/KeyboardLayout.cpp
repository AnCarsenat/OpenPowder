#include "KeyboardLayout.h"
#include "Engine.h"
#include <SDL.h>

namespace ui
{
	namespace
	{
		// The scancode of the key that types this character without modifiers on the US layout.
		int UsScancode(int key)
		{
			if (key >= 'a' && key <= 'z')
			{
				return SDL_SCANCODE_A + (key - 'a');
			}
			switch (key)
			{
			case '`' : return SDL_SCANCODE_GRAVE;
			case '-' : return SDL_SCANCODE_MINUS;
			case '=' : return SDL_SCANCODE_EQUALS;
			case '[' : return SDL_SCANCODE_LEFTBRACKET;
			case ']' : return SDL_SCANCODE_RIGHTBRACKET;
			case '\\': return SDL_SCANCODE_BACKSLASH;
			case ';' : return SDL_SCANCODE_SEMICOLON;
			case '\'': return SDL_SCANCODE_APOSTROPHE;
			case ',' : return SDL_SCANCODE_COMMA;
			case '.' : return SDL_SCANCODE_PERIOD;
			case '/' : return SDL_SCANCODE_SLASH;
			}
			return SDL_SCANCODE_UNKNOWN;
		}
	}

	int NumberRowDigit(int scan)
	{
		if (scan == SDL_SCANCODE_0)
		{
			return 0;
		}
		if (scan >= SDL_SCANCODE_1 && scan <= SDL_SCANCODE_9)
		{
			return scan - SDL_SCANCODE_1 + 1;
		}
		return -1;
	}

	int ShortcutScancode(int key, int scan)
	{
		// AZERTY has characters such as '-' on the number row, but it is still the number row.
		if (!Engine::Ref().ShortcutsFollowLayout || NumberRowDigit(scan) != -1)
		{
			return scan;
		}
		auto usScan = UsScancode(key);
		return usScan == SDL_SCANCODE_UNKNOWN ? scan : usScan;
	}

	String KeyName(int scan)
	{
		ByteString keyName = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_Scancode(scan)));
		if (!keyName.size())
		{
			keyName = SDL_GetScancodeName(SDL_Scancode(scan));
		}
		return keyName.FromUtf8();
	}

	String ShortcutKeyName(int shortcutScan)
	{
		auto matches = [shortcutScan](int scan) {
			return ShortcutScancode(SDL_GetKeyFromScancode(SDL_Scancode(scan)), scan) == shortcutScan;
		};
		// More than one key may match, prefer the one in the expected position.
		if (matches(shortcutScan))
		{
			return KeyName(shortcutScan);
		}
		for (int scan = 0; scan < SDL_NUM_SCANCODES; ++scan)
		{
			if (matches(scan))
			{
				return KeyName(scan);
			}
		}
		return KeyName(shortcutScan);
	}
}
