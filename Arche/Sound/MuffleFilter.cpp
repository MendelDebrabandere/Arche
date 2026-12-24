#include "Arche/Sound/MuffleFilter.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace arche;

void MuffleFilter::Apply(std::span<float> samples, float sampleRate, float amount)
{
	if (m_Amount == 0.f && amount == 0.f) return;

	constexpr float changeTime{ 0.4f };
	constexpr float openFrequency{ 20000.f };
	constexpr float closedFrequency{ 400.f };

	// The change is too small to hear within one part, and this keeps it out of the loop
	const float maxChange{ static_cast<float>(samples.size() / 2) / (sampleRate * changeTime) };
	m_Amount += std::clamp(amount - m_Amount, -maxChange, maxChange);

	const float frequency{ openFrequency * std::pow(closedFrequency / openFrequency, m_Amount) };
	const float speed{ 1.f - std::exp(-2.f * std::numbers::pi_v<float> * frequency / sampleRate) };

	// Following the sound slowly skips the fast waves, which are the high tones. Doing it twice skips more of them.
	for (size_t i{}; i < samples.size(); ++i)
	{
		float& first{ m_Levels[i % 2] };
		float& second{ m_Levels[i % 2 + 2] };
		first += (samples[i] - first) * speed;
		second += (first - second) * speed;
		samples[i] = second;
	}
}
