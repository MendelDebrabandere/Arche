#pragma once
#include <vector>
#include <glm/vec2.hpp>

#include "Arche/Core/Rect.h"
#include "Arche/Rendering/Color.h"
#include "Arche/Scene/Component.h"

namespace arche
{
	/**
	 * A lamp, with its owner in the middle. It lights everything around it when the scene has a dark ambient light.
	 * Put it on a child object to make it shine from somewhere else, such as the top of a lamp post.
	 */
	class LightComponent final : public Component
	{
	public:
		// From one edge to the other. A wide and low one looks like light on the ground.
		void SetSize(const glm::vec2& size) { m_Size = size; }

		// The alpha is how strong it is
		void SetColor(const Color& color) { m_Color = color; }

		// How much of the light hangs in the air around the lamp, from 0 to 1
		void SetGlow(float glow) { m_Glow = glow; }

		// How much of the light comes and goes, from 0 to 1. A candle does this, and an old lamp a little.
		void SetFlicker(float flicker) { m_Flicker = flicker; }

		// How dark it is behind everything that blocks light, from 0 for no shadows to 1. See ColliderComponent::SetBlockingLight.
		void SetShadows(float strength) { m_ShadowStrength = strength; }

		void Update() override;
		void Render() const override;
		void RenderLight() const override;
		void DescribeProperties(PropertyList& properties) override;

	private:
		Color GetColor(float strength) const;
		std::vector<Quad> FindShadows() const;

		glm::vec2 m_Size{ 100.f, 100.f };
		Color m_Color{ 255, 255, 255, 255 };
		float m_Glow{};
		float m_Flicker{};
		float m_ShadowStrength{};
		float m_Time{};
	};
}
