#include "KeyBindingsView.h"
#include "graphics/Graphics.h"
#include "gui/Style.h"
#include "gui/dialogues/ConfirmPrompt.h"
#include "gui/interface/Button.h"
#include "gui/interface/Engine.h"
#include "gui/interface/KeyboardLayout.h"
#include "gui/interface/Label.h"
#include "gui/interface/ScrollPanel.h"
#include "gui/interface/Separator.h"
#include <SDL.h>

constexpr auto rowHeight = 18;
constexpr auto slotWidth = 84;
static const String defaultStatus = "Click a field to set a key, click it twice to clear it";

// A key that the action would have if something else did not have it.
static std::optional<KeyChord> TakenDefault(KeyAction action)
{
	for (auto &chord : KeyBindings::GetInfo(action).defaults)
	{
		if (KeyBindings::Ref().TakenBy(action, chord))
		{
			return chord;
		}
	}
	return std::nullopt;
}

KeyBindingsView::KeyBindingsView() : ui::Window(ui::Point(-1, -1), ui::Point(460, 340))
{
	auto addLabel = [this](ui::Point position, ui::Point size, String text) {
		auto *label = new ui::Label(position, size, text);
		label->Appearance.HorizontalAlign = ui::Appearance::AlignLeft;
		label->Appearance.VerticalAlign = ui::Appearance::AlignMiddle;
		return label;
	};

	auto *title = addLabel({ 4, 1 }, { Size.X - 8, 22 }, "Key bindings");
	title->SetTextColour(style::Colour::InformationTitle);
	AddComponent(title);
	AddComponent(new ui::Separator({ 0, 22 }, { Size.X, 1 }));

	auto *scrollPanel = new ui::ScrollPanel({ 1, 23 }, { Size.X - 2, Size.Y - 59 });
	AddComponent(scrollPanel);
	int currentY = 6;
	for (auto action : KeyBindings::Ref().GetActions())
	{
		auto slotsX = Size.X - 12 - KeyBindings::maxChords * slotWidth;
		scrollPanel->AddChild(addLabel({ 8, currentY }, { slotsX - 12, 16 }, KeyBindings::GetInfo(action).description));
		for (int index = 0; index < KeyBindings::maxChords; ++index)
		{
			auto *button = new ui::Button({ slotsX + index * slotWidth, currentY }, { slotWidth - 4, 16 }, "");
			button->SetActionCallback({ [this, action, index] {
				ClickSlot({ action, index });
			} });
			scrollPanel->AddChild(button);
			buttons[action][index] = button;
		}
		currentY += rowHeight;
	}
	scrollPanel->InnerSize = { Size.X, currentY + 6 };

	status = addLabel({ 6, Size.Y - 35 }, { Size.X - 12, 18 }, "");
	AddComponent(status);
	SetStatus(defaultStatus);

	auto *resetButton = new ui::Button({ 0, Size.Y - 16 }, { 120, 16 }, "Reset all");
	resetButton->SetActionCallback({ [this] {
		capturing = std::nullopt;
		UpdateButtons();
		new ConfirmPrompt("Reset key bindings", "All key bindings will be set to their defaults.", { [this] {
			KeyBindings::Ref().ResetAll();
			SetStatus(defaultStatus);
			UpdateButtons();
		} }, "Reset");
	} });
	AddComponent(resetButton);

	auto *okButton = new ui::Button({ 119, Size.Y - 16 }, { Size.X - 119, 16 }, "OK");
	okButton->SetActionCallback({ [this] {
		CloseActiveWindow();
		SelfDestruct();
	} });
	AddComponent(okButton);
	SetCancelButton(okButton);
	SetOkayButton(okButton);

	UpdateButtons();
	MakeActiveWindow();
}

void KeyBindingsView::SetStatus(String text)
{
	status->SetText("\bg" + text);
}

void KeyBindingsView::UpdateButtons()
{
	for (auto action : KeyBindings::Ref().GetActions())
	{
		auto &chords = KeyBindings::Ref().Get(action);
		for (int index = 0; index < KeyBindings::maxChords; ++index)
		{
			auto *button = buttons[action][index];
			if (capturing == Slot{ action, index })
			{
				button->SetText("\boPress a key");
			}
			else if (index == 0 && chords.empty() && TakenDefault(action))
			{
				button->SetText("\bg" + KeyBindings::ChordName(action, *TakenDefault(action)) + " taken");
			}
			else
			{
				button->SetText(index < int(chords.size()) ? KeyBindings::ChordName(action, chords[index]) : String(""));
			}
			// Chords are stored without gaps, so only the first empty field is useful.
			button->Enabled = index <= int(chords.size());
		}
	}
}

void KeyBindingsView::ClickSlot(Slot slot)
{
	if (capturing == slot)
	{
		capturing = std::nullopt;
		KeyBindings::Ref().Unbind(slot.action, slot.index);
		SetStatus(defaultStatus);
	}
	else
	{
		capturing = slot;
		SetStatus("Press the new key for \bw" + KeyBindings::GetInfo(slot.action).description + "\bg, or click again to clear it");
	}
	UpdateButtons();
}

void KeyBindingsView::DoKeyPress(int key, int scan, bool repeat, bool shift, bool ctrl, bool alt)
{
	if (!capturing)
	{
		ui::Window::DoKeyPress(key, scan, repeat, shift, ctrl, alt);
		return;
	}
	// While capturing, keys such as Escape and Enter are bound rather than closing the window.
	if (repeat || KeyBindings::IsModifier(scan) || scan == SDL_SCANCODE_UNKNOWN)
	{
		return;
	}
	auto slot = *capturing;
	capturing = std::nullopt;
	KeyChord chord;
	if (KeyBindings::GetInfo(slot.action).context == keyContextPlayers)
	{
		chord.scan = scan;
	}
	else
	{
		chord = { ui::ShortcutScancode(key, scan), ctrl, shift, alt };
	}
	auto takenFrom = KeyBindings::Ref().Bind(slot.action, slot.index, chord);
	if (takenFrom)
	{
		SetStatus("\bw" + KeyBindings::ChordName(slot.action, chord) + "\bg was bound to \bw" + KeyBindings::GetInfo(*takenFrom).description + "\bg and has been removed from it");
	}
	else
	{
		SetStatus(defaultStatus);
	}
	UpdateButtons();
}

void KeyBindingsView::OnTryExit(ExitMethod method)
{
	if (method != MouseOutside)
	{
		ui::Window::OnTryExit(method);
	}
}

void KeyBindingsView::OnDraw()
{
	auto *g = GetGraphics();
	g->DrawFilledRect(RectSized(Position - Vec2{ 1, 1 }, Size + Vec2{ 2, 2 }), 0x000000_rgb);
	g->DrawRect(RectSized(Position, Size), 0xC8C8C8_rgb);
}
