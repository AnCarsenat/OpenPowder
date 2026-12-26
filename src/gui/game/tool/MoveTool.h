#pragma once
#include "Tool.h"
#include <vector>

// Grabs the powders and liquids under the brush and carries them along until the button is released.
class MoveTool: public Tool
{
	struct Grabbed
	{
		int id;
		Vec2<int> offset; // from the mouse
		Vec2<int> position; // where it was left the last time
	};
	std::vector<Grabbed> grabbed;

	void MoveTo(Simulation *sim, ui::Point position);

public:
	static constexpr auto identifier = "DEFAULT_UI_MOVE";

	MoveTool():
		Tool(0, "MOVE", "Grab powders and liquids, and drag them somewhere else.", 0x60A0C0_rgb, identifier)
	{}

	void Click(Simulation *sim, Brush const &brush, ui::Point position) override;
	void Draw(Simulation *sim, Brush const &brush, ui::Point position) override;
	void DrawLine(Simulation *sim, Brush const &brush, ui::Point position1, ui::Point position2, bool dragging) override;
	void DrawRect(Simulation *sim, Brush const &brush, ui::Point position1, ui::Point position2) override { }
	void DrawFill(Simulation *sim, Brush const &brush, ui::Point position) override { }
};
