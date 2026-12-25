#include "Tyche/Core/Tween.h"

#include <algorithm>
#include <cmath>

using namespace tyche;

namespace
{
	// Each bounce is lower and shorter than the one before
	float GetBounce(float progress)
	{
		constexpr float strength{ 7.5625f };
		constexpr struct { float End{}; float Middle{}; float Height{}; } bounces[]{ { 1.f, 0.f, 0.f }, { 2.f, 1.5f, 0.75f }, { 2.5f, 2.25f, 0.9375f }, { 2.75f, 2.625f, 0.984375f } };

		const float time{ progress * 2.75f };
		const auto it{ std::ranges::find_if(bounces, [time](const auto& bounce) { return time <= bounce.End; }) };
		const float fromMiddle{ (time - it->Middle) / 2.75f };
		return strength * fromMiddle * fromMiddle + it->Height;
	}
}

float tyche::GetEased(Ease ease, float progress)
{
	const float left{ 1.f - progress };
	switch (ease)
	{
	case Ease::In:
		return progress * progress * progress;
	case Ease::Out:
		return 1.f - left * left * left;
	case Ease::InOut:
		return progress * progress * (3.f - 2.f * progress);
	case Ease::Pop:
	{
		constexpr float overshoot{ 1.7f };
		return 1.f - left * left * (left * (overshoot + 1.f) - overshoot);
	}
	case Ease::Bounce:
		return GetBounce(progress);
	case Ease::Hop:
		return 4.f * progress * left;
	default:
		return progress;
	}
}

void Tween::Start(float start, float end, float seconds, Ease ease)
{
	m_Start = start;
	m_End = end;
	m_Duration = seconds;
	m_Ease = ease;
	m_Time = 0.f;
}

float Tween::Get(float delay) const
{
	const bool isAtEnd{ !s_HasMotion || m_Duration <= 0.f };
	const float progress{ isAtEnd ? 1.f : std::clamp((m_Time - delay) / m_Duration, 0.f, 1.f) };
	return std::lerp(m_Start, m_End, GetEased(m_Ease, progress));
}
