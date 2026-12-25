#include "ModsView.h"
#include "common/platform/Platform.h"
#include "graphics/Graphics.h"
#include "gui/Style.h"
#include "gui/dialogues/ConfirmPrompt.h"
#include "gui/interface/Button.h"
#include "gui/interface/Checkbox.h"
#include "gui/interface/Label.h"
#include "gui/interface/ScrollPanel.h"
#include "gui/interface/Separator.h"
#include "lua/CommandInterface.h"

constexpr auto rowHeight = 34;
constexpr auto reloadWidth = 50;

static ui::Label *MakeLabel(ui::Point position, ui::Point size, String text)
{
	auto *label = new ui::Label(position, size, text);
	label->Appearance.HorizontalAlign = ui::Appearance::AlignLeft;
	label->Appearance.VerticalAlign = ui::Appearance::AlignMiddle;
	return label;
}

ModsView::ModsView() : ui::Window(ui::Point(-1, -1), ui::Point(360, 280))
{
	auto *title = MakeLabel({ 4, 1 }, { Size.X - 8, 22 }, "Mods");
	title->SetTextColour(style::Colour::InformationTitle);
	AddComponent(title);
	AddComponent(new ui::Separator({ 0, 22 }, { Size.X, 1 }));

	scrollPanel = new ui::ScrollPanel({ 1, 23 }, { Size.X - 2, Size.Y - 40 });
	AddComponent(scrollPanel);

	auto *folderButton = new ui::Button({ 0, Size.Y - 16 }, { 120, 16 }, "Open mods folder");
	folderButton->SetActionCallback({ [] {
		Platform::MakeDirectory("mods");
		Platform::OpenURI(Platform::GetCwd() + "/mods");
	} });
	AddComponent(folderButton);

	auto *okButton = new ui::Button({ 119, Size.Y - 16 }, { Size.X - 119, 16 }, "OK");
	okButton->SetActionCallback({ [this] {
		CloseActiveWindow();
		SelfDestruct();
	} });
	AddComponent(okButton);
	SetCancelButton(okButton);
	SetOkayButton(okButton);

	MakeActiveWindow();
}

void ModsView::Fill()
{
	while (scrollPanel->GetChildCount())
	{
		scrollPanel->RemoveChild(0U);
	}
	auto mods = CommandInterface::Ref().GetMods();
	int currentY = 6;
	auto width = Size.X - 24;
	if (mods.empty())
	{
		auto *label = new ui::Label({ 8, currentY }, { width, 40 }, "There are no mods yet. Put .lua files into the mods folder, then open this list again.");
		label->SetMultiline(true);
		label->Appearance.HorizontalAlign = ui::Appearance::AlignLeft;
		scrollPanel->AddChild(label);
	}
	for (auto &mod : mods)
	{
		auto title = mod.title + (mod.version.size() ? " \bg" + mod.version : String(""));
		auto *checkbox = new ui::Checkbox({ 8, currentY }, { width - reloadWidth - 8, 16 }, title, "");
		checkbox->SetChecked(mod.enabled);
		checkbox->SetActionCallback({ [this, checkbox, name = mod.name, title = mod.title] {
			if (checkbox->GetChecked())
			{
				Start(name, title);
			}
			else
			{
				CommandInterface::Ref().StopMod(name);
			}
			refresh = true;
		} });
		scrollPanel->AddChild(checkbox);
		if (mod.enabled)
		{
			auto *button = new ui::Button({ width - reloadWidth + 4, currentY }, { reloadWidth, 16 }, "Reload");
			button->SetActionCallback({ [this, name = mod.name, title = mod.title] {
				Start(name, title);
				refresh = true;
			} });
			scrollPanel->AddChild(button);
		}
		String details = "\bg" + mod.description;
		if (mod.newRisks.size())
		{
			details = "\boNot loaded: it has changed, press Reload to see what it can do";
		}
		else if (mod.error.size())
		{
			details = "\br" + mod.error;
		}
		scrollPanel->AddChild(MakeLabel({ 24, currentY + 14 }, { width - 24, 16 }, details));
		currentY += rowHeight;
	}
	scrollPanel->InnerSize = { Size.X, currentY + 6 };
}

void ModsView::Start(ByteString name, String title)
{
	auto risks = CommandInterface::Ref().StartMod(name, false);
	if (risks.empty())
	{
		return;
	}
	StringBuilder message;
	message << "This mod can do more than change the game:\n";
	for (auto &risk : risks)
	{
		message << "\n\bo" << risk.call.FromUtf8() << "\bw: " << risk.reason;
	}
	message << "\n\nOnly switch it on if you trust whoever wrote it.";
	new ConfirmPrompt("Switch on " + title + "?", message.Build(), { [this, name] {
		CommandInterface::Ref().StartMod(name, true);
		refresh = true;
	} }, "Switch on");
}

void ModsView::OnTick()
{
	// Not right away, because the button that was clicked is among what is replaced.
	if (refresh)
	{
		refresh = false;
		Fill();
	}
}

void ModsView::OnDraw()
{
	auto *g = GetGraphics();
	g->DrawFilledRect(RectSized(Position - Vec2{ 1, 1 }, Size + Vec2{ 2, 2 }), 0x000000_rgb);
	g->DrawRect(RectSized(Position, Size), 0xC8C8C8_rgb);
}
