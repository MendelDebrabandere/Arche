#include "Arche/Rendering/Panel.h"

#include "Arche/Rendering/Renderer.h"

namespace
{
	void RenderRoundedRect(const SDL_Rect& rect, const SDL_Color& color)
	{
		const auto& renderer{ arche::Renderer::GetInstance() };
		renderer.RenderRect({ rect.x + 1, rect.y, rect.w - 2, 1 }, color);
		renderer.RenderRect({ rect.x, rect.y + 1, rect.w, rect.h - 2 }, color);
		renderer.RenderRect({ rect.x + 1, rect.y + rect.h - 1, rect.w - 2, 1 }, color);
	}

	SDL_Rect Shrink(const SDL_Rect& rect, int amount)
	{
		return { rect.x + amount, rect.y + amount, rect.w - amount * 2, rect.h - amount * 2 };
	}
}

void arche::RenderPanel(const SDL_Rect& rect, const PanelStyle& style)
{
	RenderRoundedRect(rect, style.Outline);
	RenderRoundedRect(Shrink(rect, 1), style.Border);
	Renderer::GetInstance().RenderRect(Shrink(rect, 2), style.Outline);
	Renderer::GetInstance().RenderRect(Shrink(rect, 3), style.Fill);
}
