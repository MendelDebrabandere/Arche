#include "Tyche/Rendering/Panel.h"

#include "Tyche/Rendering/Renderer.h"

using namespace tyche;

namespace
{
	void RenderRoundedRect(const Rect& rect, const Color& color)
	{
		const auto& renderer{ Renderer::GetInstance() };
		renderer.RenderRect({ rect.x + 1, rect.y, rect.w - 2, 1 }, color);
		renderer.RenderRect({ rect.x, rect.y + 1, rect.w, rect.h - 2 }, color);
		renderer.RenderRect({ rect.x + 1, rect.y + rect.h - 1, rect.w - 2, 1 }, color);
	}

	Rect Shrink(const Rect& rect, int amount)
	{
		return { rect.x + amount, rect.y + amount, rect.w - amount * 2, rect.h - amount * 2 };
	}
}

void tyche::RenderPanel(const Rect& rect, const PanelStyle& style)
{
	RenderRoundedRect(rect, style.Outline);
	RenderRoundedRect(Shrink(rect, 1), style.Border);
	Renderer::GetInstance().RenderRect(Shrink(rect, 2), style.Outline);
	Renderer::GetInstance().RenderRect(Shrink(rect, 3), style.Fill);
}

void tyche::RenderSlantedRect(const Rect& rect, const Color& color)
{
	constexpr int slope{ 3 };
	for (int row{}; row < rect.h; ++row)
	{
		Renderer::GetInstance().RenderRect({ rect.x + (rect.h - 1 - row) / slope, rect.y + row, rect.w, 1 }, color);
	}
}
