#pragma once
#include <glm/vec2.hpp>

#include "Tyche/Scene/Component.h"

namespace tyche
{
	/**
	 * Moves its owner back and forth between two positions, slower near both ends. It never stops.
	 */
	class SwingComponent final : public Component
	{
	public:
		// The seconds are for the whole way there and back
		void Swing(const glm::vec2& start, const glm::vec2& end, float seconds);

		void Update() override;

	private:
		glm::vec2 m_Start{};
		glm::vec2 m_End{};
		float m_Time{};
		float m_Period{ 1.f };
	};
}
