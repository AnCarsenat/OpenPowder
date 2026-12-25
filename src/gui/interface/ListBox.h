#pragma once
#include "ScrollPanel.h"
#include <functional>

namespace ui
{
	// Rows of text that scroll, one of which can be selected.
	class ListBox : public ScrollPanel
	{
		class Rows;
		Rows *rows; // the only child

		std::vector<String> items;
		int selected = -1;
		std::function<void ()> onSelect;

	public:
		static constexpr int rowHeight = 14;

		ListBox(Point position, Point size);

		void SetItems(std::vector<String> newItems); // nothing is selected afterwards
		const std::vector<String> &GetItems() const
		{
			return items;
		}

		void SetSelected(int index); // scrolls there; -1 is none
		int GetSelected() const
		{
			return selected;
		}

		void SetOnSelect(std::function<void ()> newOnSelect) // only called when the user does it
		{
			onSelect = newOnSelect;
		}

		void Draw(const Point &screenPos) override;
		void XTick() override;
	};
}
