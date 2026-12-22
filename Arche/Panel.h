#pragma once
#include <SDL_pixels.h>
#include <SDL_rect.h>

namespace arche
{
	// The colors of a box in the interface
	struct PanelStyle
	{
		SDL_Color Outline{};
		SDL_Color Border{};
		SDL_Color Fill{};
		SDL_Color Text{};
	};

	// Draws a box with a border and slightly rounded corners
	void RenderPanel(const SDL_Rect& rect, const PanelStyle& style);
}
