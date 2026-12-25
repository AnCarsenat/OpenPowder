#pragma once
#include "gui/game/KeyBindings.h"
#include "gui/interface/Window.h"
#include <array>
#include <map>

namespace ui
{
	class Button;
	class Label;
	class ScrollPanel;
}

class KeyBindingsView : public ui::Window
{
	struct Slot
	{
		KeyAction action;
		int index;

		bool operator ==(const Slot &) const = default;
	};

	std::map<KeyAction, std::array<ui::Button *, KeyBindings::maxChords>> buttons;
	ui::Label *status{};
	std::optional<Slot> capturing;

	void ClickSlot(Slot slot);
	void UpdateButtons();
	void SetStatus(String text);

public:
	KeyBindingsView();

	void OnDraw() override;
	void OnTryExit(ExitMethod method) override;
	void DoKeyPress(int key, int scan, bool repeat, bool shift, bool ctrl, bool alt) override;
};
