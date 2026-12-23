#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <numbers>
#include <vector>

#include "Arche/Scene/Camera.h"
#include "Arche/Sound/Hearing.h"
#include "Arche/Sound/SoundFilters.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	constexpr float g_SampleRate{ 44100.f };

	// Half a second of one tone, on both sides
	std::vector<std::int16_t> MakeTone(float frequency)
	{
		std::vector<std::int16_t> samples(static_cast<size_t>(g_SampleRate));
		for (size_t i{}; i < samples.size(); ++i)
		{
			const float time{ static_cast<float>(i / 2) / g_SampleRate };
			samples[i] = static_cast<std::int16_t>(10000.f * std::sin(2.f * std::numbers::pi_v<float> * frequency * time));
		}
		return samples;
	}

	// How loud the end of it is, where every filter is done changing
	int GetPeak(const std::vector<std::int16_t>& samples)
	{
		int peak{};
		for (size_t i{ samples.size() * 9 / 10 }; i < samples.size(); ++i)
		{
			peak = std::max(peak, std::abs(static_cast<int>(samples[i])));
		}
		return peak;
	}

	int CountWaves(const std::vector<std::int16_t>& samples)
	{
		int count{};
		for (size_t i{ 2 }; i < samples.size(); i += 2)
		{
			if (samples[i - 2] < 0 && samples[i] >= 0)
				++count;
		}
		return count;
	}
}

TEST("A wall keeps the high tones away, and lets the low ones through")
{
	std::vector<std::int16_t> high{ MakeTone(5000.f) };
	MuffleFilter{}.Apply(high, 1.f);
	std::vector<std::int16_t> low{ MakeTone(80.f) };
	MuffleFilter{}.Apply(low, 1.f);
	CHECK(GetPeak(high) < 500);
	CHECK(GetPeak(low) > 9000);

	std::vector<std::int16_t> clear{ MakeTone(5000.f) };
	MuffleFilter{}.Apply(clear, 0.f);
	CHECK(clear == MakeTone(5000.f));
}

TEST("A sound is muffled gradually")
{
	MuffleFilter filter{};
	std::vector<std::int16_t> tone{ MakeTone(5000.f) };
	filter.Apply({ tone.data(), 2000 }, 1.f);
	CHECK(*std::max_element(tone.begin(), tone.begin() + 2000) > 5000);
}

TEST("A higher sound has the same waves in less time")
{
	const std::vector<std::int16_t> tone{ MakeTone(200.f) };
	const std::vector<std::int16_t> higher{ ChangePitch(tone, 1.25f) };
	CHECK(IsNear(static_cast<float>(higher.size()), static_cast<float>(tone.size()) / 1.25f, 4.f));
	CHECK(std::abs(CountWaves(higher) - CountWaves(tone)) <= 1);

	const std::vector<std::int16_t> lower{ ChangePitch(tone, 0.8f) };
	CHECK(lower.size() > tone.size());
	CHECK(std::abs(CountWaves(lower) - CountWaves(tone)) <= 1);
	CHECK(ChangePitch({}, 2.f).empty());
}

TEST("A sound comes from where it is on the screen, and fades out next to it")
{
	Camera camera{};
	const Camera::View view{ camera.GetView({ 160.f, 90.f }) };
	const auto hear = [&](float x) { return Hear(camera, { view.Center.x + x, 0.f }); };

	CHECK(hear(0.f).Pan == 0.f);
	CHECK(IsNear(hear(0.f).Volume, 1.f));
	CHECK(hear(-50.f).Pan < 0.f);
	CHECK(hear(50.f).Pan > 0.f);
	CHECK(hear(5000.f).Pan == 1.f);
	CHECK(hear(5000.f).Volume == 0.f);
	CHECK(hear(20.f).Volume > hear(120.f).Volume);

	// It moves to the other side when the camera goes past it
	camera.SetPosition({ 100.f, 0.f });
	CHECK(hear(50.f).Pan < 0.f);
}
