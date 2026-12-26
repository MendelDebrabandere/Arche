#include "Editor/Zoom.h"

#include <algorithm>
#include <array>

namespace
{
	constexpr std::array g_Zooms{ tyche::g_SmallestZoom, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 3.f, 4.f, 6.f, 8.f, 12.f, tyche::g_LargestZoom };
}

float tyche::GetNextZoom(float zoom, float wheel)
{
	if (wheel > 0.f)
	{
		const auto it{ std::ranges::upper_bound(g_Zooms, zoom) };
		return it == g_Zooms.end() ? g_LargestZoom : *it;
	}

	const auto it{ std::ranges::lower_bound(g_Zooms, zoom) };
	return it == g_Zooms.begin() ? g_SmallestZoom : *std::prev(it);
}
