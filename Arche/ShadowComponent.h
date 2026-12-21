#pragma once
#include "Component.h"

namespace arche
{
	/**
	 * Draws a soft round shadow on the ground, at the position of its owner
	 */
	class ShadowComponent final : public Component
	{
	public:
		ShadowComponent() = default;
		~ShadowComponent() override = default;

		ShadowComponent(const ShadowComponent& other) = delete;
		ShadowComponent(ShadowComponent&& other) = delete;
		ShadowComponent& operator=(const ShadowComponent& other) = delete;
		ShadowComponent& operator=(ShadowComponent&& other) = delete;

		void SetWidth(int width) { m_Width = width; }

		void Render() const override;

	private:
		int m_Width{ 12 };
	};
}
