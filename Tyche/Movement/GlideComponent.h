#pragma once
#include <glm/vec2.hpp>

#include "Tyche/Core/Tween.h"
#include "Tyche/Scene/Component.h"

namespace tyche
{
	/**
	 * Moves its owner to a position in a straight line, and gets there after a fixed time.
	 * It can start and stop gently, see Ease.
	 */
	class GlideComponent final : public Component
	{
	public:
		void GlideTo(const glm::vec2& position, float seconds, Ease ease = Ease::Linear);

		void Update() override;

	private:
		glm::vec2 m_Start{};
		glm::vec2 m_Destination{};
		float m_Time{};
		float m_Duration{};
		Ease m_Ease{};
	};
}
