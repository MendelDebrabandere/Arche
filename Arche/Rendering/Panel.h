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
}
