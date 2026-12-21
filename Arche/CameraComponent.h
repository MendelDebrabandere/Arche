#pragma once
#include <glm/vec2.hpp>

#include "Component.h"

namespace arche
{
	/**
	 * Makes the camera of the scene follow the owner of this component
	 */
	class CameraComponent final : public Component
	{
	public:
		CameraComponent() = default;
		~CameraComponent() override = default;

		CameraComponent(const CameraComponent& other) = delete;
		CameraComponent(CameraComponent&& other) = delete;
		CameraComponent& operator=(const CameraComponent& other) = delete;
		CameraComponent& operator=(CameraComponent&& other) = delete;

		// The camera never shows anything outside of the world
		void SetWorldSize(const glm::vec2& size) { m_WorldSize = size; }

		void Update() override;

	private:
		glm::vec2 m_WorldSize{};
	};
}
