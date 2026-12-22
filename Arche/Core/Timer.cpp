#include "Arche/Core/Timer.h"

#include <algorithm>

using namespace arche;

void Time::Init()
{
	// setup m_LastTime
	m_LastTime = std::chrono::high_resolution_clock::now();
	m_StartTime = std::chrono::high_resolution_clock::now();
}

void Time::Update()
{
	// Get the current time
	const auto currTime{ std::chrono::high_resolution_clock::now() };

	// Leave the time that the game is paused out of the total
	if (m_IsPaused)
		m_StartTime += currTime - m_LastTime;

	// Update m_DeltaTime and m_TotalTime
	// A long frame, such as while the window is dragged, may not make objects jump through walls
	constexpr float maxDeltaTime{ 0.05f };
	m_DeltaTime = m_IsPaused ? 0.f : std::min(std::chrono::duration<float>(currTime - m_LastTime).count(), maxDeltaTime);
	m_TotalTime = std::chrono::duration<float>(currTime - m_StartTime).count();

	// Store the time for next frame
	m_LastTime = currTime;
}

void Time::SetFixedTimeStep(float fixedTimeStep)
{
	m_FixedTimeStep = fixedTimeStep;
}
