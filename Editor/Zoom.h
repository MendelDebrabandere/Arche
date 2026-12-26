#pragma once

namespace tyche
{
	constexpr float g_SmallestZoom{ 0.25f }; // The picture of the viewport still fits in the largest texture of a graphics card
	constexpr float g_LargestZoom{ 16.f };

	// The next step in or out, depending on which way the mouse wheel turned
	float GetNextZoom(float zoom, float wheel);
}
