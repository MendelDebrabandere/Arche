#pragma once
#include <glm/vec2.hpp>

#include "Component.h"

namespace arche
{
	/**
	 * Moves its owner to a position in a straight line, and gets there after a fixed time.
	 */
	class GlideComponent final : public Component
	{
	public:
		GlideComponent() = default;
		~GlideComponent() override = default;

		GlideComponent(const GlideComponent& other) = delete;
		GlideComponent(GlideComponent&& other) = delete;
		GlideComponent& operator=(const GlideComponent& other) = delete;
		GlideComponent& operator=(GlideComponent&& other) = delete;

		void GlideTo(const glm::vec2& position, float seconds);

		void Update() override;

	private:
		glm::vec2 m_Destination{};
		float m_TimeLeft{};
	};
}
