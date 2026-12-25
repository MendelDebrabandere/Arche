#pragma once
#include <cstdint>

namespace tyche
{
	// Each part goes from 0 to 255. Without alpha it is invisible.
	struct Color
	{
		std::uint8_t r{};
		std::uint8_t g{};
		std::uint8_t b{};
		std::uint8_t a{};

		bool operator==(const Color& other) const = default;
	};
}
