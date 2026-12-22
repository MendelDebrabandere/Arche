#pragma once
#include <chrono>
#include "Arche/Core/Singleton.h"

namespace arche
{
	class Time final : public Singleton<Time>
	{
	public:
		void Init();

		void Update();

		void SetFixedTimeStep(float fixedTimeStep);

		// Without any time going by, everything that moves stands still
		void SetPaused(bool isPaused) { m_IsPaused = isPaused; }

		float GetFixedTimeStep() const { return m_FixedTimeStep; }
		float GetDelta() const { return m_DeltaTime; }
		float GetTotal() const { return m_TotalTime; }
	private:
		std::chrono::steady_clock::time_point m_StartTime{};
		std::chrono::steady_clock::time_point m_LastTime{};

		float m_DeltaTime{};
		float m_FixedTimeStep{};
		float m_TotalTime{};
		bool m_IsPaused{};
	};
}

