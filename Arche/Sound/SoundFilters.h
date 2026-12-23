#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace arche
{
	// These work on samples of 16 bits, with the left and the right one after each other

	/**
	 * Takes away the high tones, like a wall does
	 */
	class MuffleFilter final
	{
	public:
		// The filter gradually goes to this amount, from 0 for no difference to 1 for a thick wall
		void Apply(std::span<std::int16_t> samples, float amount);

	private:
		float m_Amount{};
		std::array<float, 4> m_Levels{}; // For the left and the right, twice
	};

	// Makes a sound higher and faster, or lower and slower
	std::vector<std::int16_t> ChangePitch(std::span<const std::int16_t> samples, float pitch);
}
