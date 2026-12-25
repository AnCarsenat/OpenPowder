#pragma once
#include "common/String.h"
#include "gui/interface/Window.h"

namespace ui
{
	class ScrollPanel;
}

// The list of mods, where they are switched on and off and reloaded.
class ModsView : public ui::Window
{
	ui::ScrollPanel *scrollPanel{};
	bool refresh = true;

	void Fill();
	void Start(ByteString name, String title);

public:
	ModsView();

	void OnTick() override;
	void OnDraw() override;
};
