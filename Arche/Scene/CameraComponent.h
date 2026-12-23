#pragma once
#include <glm/vec2.hpp>

#include "Arche/Scene/Component.h"

namespace arche
{
	/**
	 * Makes the camera of the scene follow the owner of this component
	 */
	class CameraComponent final : public Component
	{
	public:
		// The camera never shows anything outside of the world
		void SetWorldSize(const glm::vec2& size) { m_WorldSize = size; }

		void Update() override;
		void DescribeProperties(PropertyList& properties) override;

	private:
		glm::vec2 m_WorldSize{};
	};
}
