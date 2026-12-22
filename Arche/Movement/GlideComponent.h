#pragma once
#include <glm/vec2.hpp>

#include "Arche/Scene/Component.h"

namespace arche
{
	/**
	 * Moves its owner to a position in a straight line, and gets there after a fixed time.
	 */
	class GlideComponent final : public Component
	{
	public:
		void GlideTo(const glm::vec2& position, float seconds);

		void Update() override;

	private:
		glm::vec2 m_Destination{};
		float m_TimeLeft{};
	};
}
