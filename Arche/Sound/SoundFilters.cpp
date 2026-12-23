#include "Arche/Sound/SoundFilters.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace arche;

void MuffleFilter::Apply(std::span<std::int16_t> samples, float amount)
{
	if (m_Amount == 0.f && amount == 0.f) return;

	constexpr float sampleRate{ 44100.f };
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
		first += (static_cast<float>(samples[i]) - first) * speed;
		second += (first - second) * speed;
		samples[i] = static_cast<std::int16_t>(second);
	}
}

std::vector<std::int16_t> arche::ChangePitch(std::span<const std::int16_t> samples, float pitch)
{
	const size_t oldCount{ samples.size() / 2 };
	if (oldCount == 0) return {};

	std::vector<std::int16_t> result(static_cast<size_t>(static_cast<float>(oldCount) / pitch) * 2);
	for (size_t i{}; i < result.size(); ++i)
	{
		// Somewhere between two of the old samples
		const float position{ static_cast<float>(i / 2) * pitch };
		const size_t before{ std::min(static_cast<size_t>(position), oldCount - 1) };
		const size_t after{ std::min(before + 1, oldCount - 1) };
		const auto left{ static_cast<float>(samples[before * 2 + i % 2]) };
		const auto right{ static_cast<float>(samples[after * 2 + i % 2]) };
		result[i] = static_cast<std::int16_t>(std::lerp(left, right, position - static_cast<float>(before)));
	}
	return result;
}
