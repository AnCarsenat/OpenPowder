#include "ListBox.h"
#include "graphics/Graphics.h"
#include <algorithm>

namespace ui
{
	class ListBox::Rows : public Component
	{
		ListBox &list;
		int hovered = -1;

		int RowAt(int y) const
		{
			auto row = y / rowHeight;
			return y >= 0 && row < int(list.items.size()) ? row : -1;
		}

	public:
		Rows(ListBox &newList) : Component({ 0, 0 }, { 0, 0 }), list(newList)
		{
		}

		void Draw(const Point &screenPos) override
		{
			auto *g = GetGraphics();
			auto first = std::max(0, -list.ViewportPosition.Y / rowHeight);
			auto last = std::min(int(list.items.size()) - 1, (list.Size.Y - list.ViewportPosition.Y) / rowHeight);
			for (int i = first; i <= last; i++)
			{
				auto rect = RectSized(screenPos + Vec2{ 0, i * rowHeight }, Vec2{ Size.X, rowHeight });
				if (i == list.selected)
				{
					g->DrawFilledRect(rect, 0xFFFFFF_rgb);
				}
				else if (i == hovered && MouseInside)
				{
					g->DrawFilledRect(rect, 0x323232_rgb);
				}
				g->BlendText(rect.pos + Vec2{ 4, 3 }, list.items[i], (i == list.selected ? 0x000000_rgb : 0xFFFFFF_rgb).WithAlpha(255));
			}
		}

		void OnMouseHover(int x, int y) override
		{
			hovered = RowAt(y);
		}

		void OnMouseClick(int x, int y, unsigned int button) override
		{
			auto row = RowAt(y);
			if (row >= 0)
			{
				list.selected = row;
				if (list.onSelect)
				{
					list.onSelect();
				}
			}
		}
	};

	ListBox::ListBox(Point position, Point size) : ScrollPanel(position, size), rows(new Rows(*this))
	{
		AddChild(rows);
		SetItems({});
	}

	void ListBox::SetItems(std::vector<String> newItems)
	{
		items = newItems;
		selected = -1;
		SetScrollPosition(0);
	}

	void ListBox::SetSelected(int index)
	{
		selected = index >= 0 && index < int(items.size()) ? index : -1;
		if (selected >= 0)
		{
			auto top = -ViewportPosition.Y;
			auto position = std::clamp(top, (selected + 1) * rowHeight - Size.Y, selected * rowHeight);
			SetScrollPosition(std::max(0, position));
		}
	}

	void ListBox::XTick()
	{
		auto height = int(items.size()) * rowHeight;
		rows->Size = { Size.X, height };
		InnerSize = { Size.X, height };
		ScrollPanel::XTick();
	}

	void ListBox::Draw(const Point &screenPos)
	{
		auto *g = GetGraphics();
		g->DrawFilledRect(RectSized(screenPos, Size), 0x000000_rgb);
		ScrollPanel::Draw(screenPos);
		g->DrawRect(RectSized(screenPos - Vec2{ 1, 1 }, Size + Vec2{ 2, 2 }), 0xC8C8C8_rgb);
	}
}
