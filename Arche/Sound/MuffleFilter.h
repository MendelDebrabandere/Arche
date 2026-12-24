#pragma once
#include <array>
#include <span>

namespace arche
{
	/**
	 * Takes away the high tones, like a wall does
	 */
	class MuffleFilter final
	{
	public:
		// The samples have the left and the right one after each other, and the rate is how many of both there are in a second.
		// The filter gradually goes to this amount, from 0 for no difference to 1 for a thick wall.
		void Apply(std::span<float> samples, float sampleRate, float amount);

	private:
		float m_Amount{};
		std::array<float, 4> m_Levels{}; // For the left and the right, twice
	};
}
