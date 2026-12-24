#pragma once
#include <glm/vec2.hpp>

#include "Arche/Core/Tween.h"
#include "Arche/Scene/Component.h"

namespace arche
{
	/**
	 * Jumps on the spot, such as from joy or a fright. Only the sprite goes up, so a shadow stays on the ground.
	 * It needs a SpriteComponent on the same object.
	 */
	class HopComponent final : public Component
	{
	public:
		void Hop(float height = 6.f, float seconds = 0.25f);

		void Update() override;

	private:
		glm::vec2 m_GroundOffset{}; // Of the sprite, when it isn't jumping
		Tween m_Height{};
		bool m_IsHopping{};
	};
}
