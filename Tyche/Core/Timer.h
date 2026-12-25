#pragma once
#include <chrono>
#include "Tyche/Core/Singleton.h"

namespace tyche
{
	class Time final : public Singleton<Time>
	{
	public:
		void Init();

		// Starts a new frame, and measures how long the last one took
		void Update();
		// Starts a new frame that took this long, whatever the real clock says. This makes tests exact.
		void Advance(float seconds);

		void SetFixedTimeStep(float fixedTimeStep);

		// Without any time going by, everything that moves stands still
		void SetPaused(bool isPaused) { m_IsPaused = isPaused; }

		float GetFixedTimeStep() const { return m_FixedTimeStep; }
		float GetDelta() const { return m_DeltaTime; }
		// Also goes on during a pause, for the menu that is open then
		float GetRealDelta() const { return m_RealDeltaTime; }
		float GetTotal() const { return static_cast<float>(m_TotalTime); }
	private:
		std::chrono::steady_clock::time_point m_LastTime{};

		float m_DeltaTime{};
		float m_RealDeltaTime{};
		float m_FixedTimeStep{};
		double m_TotalTime{}; // A float would lose precision while it adds up many small frames
		bool m_IsPaused{};
	};
}

