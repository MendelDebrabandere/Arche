#pragma once
#include "Arche/Core/Rect.h"
#include "Arche/Rendering/Color.h"

namespace arche
{
	// The colors of a box in the interface
	struct PanelStyle
	{
		Color Outline{};
		Color Border{};
		Color Fill{};
		Color Text{};
	};

	// Draws a box with a border and slightly rounded corners
	void RenderPanel(const Rect& rect, const PanelStyle& style);

	// A box that leans to the right. The rectangle is where its bottom is.
	void RenderSlantedRect(const Rect& rect, const Color& color);
}
