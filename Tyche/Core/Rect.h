#pragma once
#include <array>
#include <glm/vec2.hpp>

namespace tyche
{
	// In whole pixels, for pictures and the interface
	struct Rect
	{
		int x{};
		int y{};
		int w{};
		int h{};
	};

	// Four corners in the world, in order
	using Quad = std::array<glm::vec2, 4>;

	// An area in the world
	struct FloatRect
	{
		float x{};
		float y{};
		float w{};
		float h{};

		// The right and bottom edges aren't part of it, so two areas next to each other never contain the same point
		bool Contains(const glm::vec2& point) const
		{
			return point.x >= x && point.x < x + w && point.y >= y && point.y < y + h;
		}

		// Only touching doesn't count, and something without a size never overlaps
		bool Overlaps(const FloatRect& other) const
		{
			return w > 0.f && h > 0.f && other.w > 0.f && other.h > 0.f
				&& x < other.x + other.w && other.x < x + w
				&& y < other.y + other.h && other.y < y + h;
		}
	};
}
