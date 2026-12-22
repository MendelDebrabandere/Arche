#pragma once
#include <glm/glm.hpp>
#include "Arche/Scene/Component.h"

namespace arche
{
	class Transform final : public Component
	{
	public:
		const glm::vec2& GetLocalPosition() const { return m_LocalPosition; }
		const glm::vec2& GetWorldPosition();
		void SetLocalPosition(float x, float y);
		void SetLocalPosition(const glm::vec2& position);
		void SetWorldPosition(float x, float y);
		void SetWorldPosition(const glm::vec2& position);
		void Translate(float x, float y);
		void Translate(glm::vec2 vec);
	private:
		void EnableChangedFlag();
		void UpdateWorldPosition();

		glm::vec2 m_LocalPosition{};
		glm::vec2 m_WorldPosition{};

		bool m_HasChanged{true};
	};
}
