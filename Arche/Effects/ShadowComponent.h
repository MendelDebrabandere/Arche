#pragma once
#include "Arche/Scene/Component.h"

namespace arche
{
	/**
	 * Draws a soft round shadow on the ground, at the position of its owner
	 */
	class ShadowComponent final : public Component
	{
	public:
		void SetWidth(int width) { m_Width = width; }

		void Render() const override;
		void DescribeProperties(PropertyList& properties) override;

	private:
		int m_Width{ 12 };
	};
}
