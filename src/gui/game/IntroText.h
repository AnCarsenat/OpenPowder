#pragma once
#include "Config.h"
#include "SimulationConfig.h"
#include "common/String.h"
#include "KeyBindings.h"
#include <cstring>

inline ByteString VersionInfo()
{
	ByteStringBuilder sb;
	sb << DISPLAY_VERSION[0] << "." << DISPLAY_VERSION[1];
	if constexpr (!SNAPSHOT)
	{
		sb << "." << APP_VERSION.build;
	}
	sb << " " << IDENT;
	if constexpr (MOD)
	{
		sb << " MOD " << MOD_ID << " UPSTREAM " << UPSTREAM_VERSION.build;
	}
	if constexpr (SNAPSHOT)
	{
		sb << " SNAPSHOT " << APP_VERSION.build;
	}
	if constexpr (LUACONSOLE)
	{
		sb << " LUACONSOLE";
	}
	if constexpr (NOHTTP)
	{
		sb << " NOHTTP";
	}
	else if constexpr (ENFORCE_HTTPS)
	{
		sb << " HTTPS";
	}
	if constexpr (DEBUG)
	{
		sb << " DEBUG";
	}
	return sb.Build();
}

inline ByteString IntroText()
{
	auto key = [](KeyAction action) {
		return KeyBindings::Ref().Name(action).ToUtf8();
	};
	ByteStringBuilder sb;
	sb << "\bl\bU" << APPNAME << "\bU - Version " << DISPLAY_VERSION[0] << "." << DISPLAY_VERSION[1] << " - https://powdertoy.co.uk, irc.libera.chat #powder, https://tpt.io/discord\n"
	      "\n"
	      "\n"
	      "\bgPress \bo'" << key(keyActionHelp) << "'\bg to show or hide this text.\n"
	      "\n"
	      "\bgTo choose a material, hover over one of the icons on the right, it will show a selection of elements in that group.\n"
	      "Pick your material from the menu using \bomouse left/right\bg buttons.\n"
	      "Draw freeform lines by dragging your mouse left/right button across the drawing area.\n"
	      "\n"
	      "Use \boAlt+wheel\bg, or \bo'" << key(keyActionBrushShrink) << "'\bg and \bo'" << key(keyActionBrushGrow) << "'\bg, to change the tool size for particles. Press \bo" << key(keyActionBrushShape) << "\bg to change the brush shape.\n"
	      "\boMiddle click\bg or \boAlt+click\bg to \"sample\" the particles.\n"
	      "\boCtrl+Alt+click\bg a particle to choose what to replace. \bo'" << key(keyActionReplaceMode) << "'\bg only replaces it with what you draw, \bo'" << key(keyActionSpecificDelete) << "'\bg only deletes it.\n"
	      "\bo" << key(keyActionCopy) << "\bg, \bo" << key(keyActionCut) << "\bg and \bo" << key(keyActionPaste) << "\bg are copy, cut and paste respectively.\n"
	      "When pasting, use \bo'" << key(keyActionPasteRotate) << "'\bg to rotate, \bo" << key(keyActionPasteMirrorHorizontal) << "\bg and \bo" << key(keyActionPasteMirrorVertical) << "\bg to mirror horizontally or vertically.\n"
	      "\boShift+drag\bg will create straight lines of particles. \boShift+Alt+drag\bg for horizontal, vertical and diagonal lines.\n"
	      "\boCtrl+drag\bg will result in filled rectangles. \boCtrl+Alt+drag\bg for filled squares. \boCtrl+Shift+click\bg will flood-fill a closed area.\n"
	      "\n"
	      "\bo" << key(keyActionPause) << "\bg can be used to pause physics. Use \bo'" << key(keyActionFrameStep) << "'\bg to step ahead by one frame, \bo'" << key(keyActionReloadSimulation) << "'\bg to reload simulation.\n"
	      "\bo" << key(keyActionUndo) << "\bg will act as undo, \bo" << key(keyActionRedo) << "\bg as redo.\n"
	      "Use \bo'" << key(keyActionStampSelection) << "'\bg to save parts of the window as 'stamps'. \bo'" << key(keyActionLastStamp) << "'\bg loads the most recent stamp, \bo'" << key(keyActionStampLibrary) << "'\bg shows a library of stamps you saved.\n"
	      "\n"
	      "Use \bo0-9\bg to select a view mode.\n"
	      "Use \bo'" << key(keyActionHud) << "'\bg to toggle the HUD. Use \bo'" << key(keyActionDebugHud) << "'\bg to toggle debug mode in the HUD.\n"
	      "The \bomouse wheel\bg, \bo" << key(keyActionZoomIn) << "\bg and \bo" << key(keyActionZoomOut) << "\bg zoom the entire view. \boMiddle button drag\bg moves it, \bo" << key(keyActionZoomReset) << "\bg resets it.\n"
	      "Zoom out and build outside of the world to make it bigger. \bo" << key(keyActionFitWorld) << "\bg removes the empty space around what is in it.\n"
	      "Use \bo'" << key(keyActionZoomWindow) << "'\bg for a zoom tool. Click to make the drawable zoom window stay around. Use the wheel to change the zoom strength.\n"
	      "Use \bo" << key(keyActionFindElement) << "\bg to highlight a selected element on the screen.\n"
	      "\n";
	if constexpr (BETA)
	{
		sb << "\brThis is a BETA, you cannot save things publicly, nor open local saves and stamps made with it in older versions.\n"
		      "\brIf you are planning on publishing any saves, use the release version.\n";
	}
	else
	{
		sb << "\bgTo use online features such as saving, you need to register at: \br" << SERVER << "/Register.html\n";
	}
	if constexpr (std::string_view(IDENT_PLATFORM) == "EMSCRIPTEN")
	{
		sb << "\brLocal saves and other data are managed by your browser and may be deleted unexpectedly. \bgIf in doubt, save online.\n";
	}
	sb << "\n\bt" << VersionInfo();
	return sb.Build();
}
