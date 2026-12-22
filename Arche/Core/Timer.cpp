#include "Arche/Core/Timer.h"

#include <algorithm>

using namespace arche;

void Time::Init()
{
	m_LastTime = std::chrono::steady_clock::now();
}

void Time::Update()
{
	const auto currentTime{ std::chrono::steady_clock::now() };
	Advance(std::chrono::duration<float>(currentTime - m_LastTime).count());
	m_LastTime = currentTime;
}

void Time::Advance(float seconds)
{
	// A long frame, such as while the window is dragged, may not make objects jump through walls
	constexpr float maxDeltaTime{ 0.05f };
	m_RealDeltaTime = std::min(seconds, maxDeltaTime);
	m_DeltaTime = m_IsPaused ? 0.f : m_RealDeltaTime;
	m_TotalTime += m_IsPaused ? 0.f : seconds;
}

void Time::SetFixedTimeStep(float fixedTimeStep)
{
	m_FixedTimeStep = fixedTimeStep;
}
