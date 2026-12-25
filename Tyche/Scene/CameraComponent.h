#pragma once
#include <glm/vec2.hpp>

#include "Tyche/Scene/Component.h"

namespace tyche
{
	/**
	 * Makes the camera of the scene follow the owner of this component
	 */
	class CameraComponent final : public Component
	{
	public:
		// The camera never shows anything outside of the world
		void SetWorldSize(const glm::vec2& size) { m_WorldSize = size; }

		// How fast it catches up with its owner, such as 5. With 0 it is never behind, which is also how it starts out.
		void SetSpeed(float speed) { m_Speed = speed; }

		void Update() override;
		void DescribeProperties(PropertyList& properties) override;

	private:
		glm::vec2 m_WorldSize{};
		float m_Speed{};
	};
}
