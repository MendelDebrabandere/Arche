#pragma once
#include "Arche/Core/Rect.h"
#include "Arche/Scene/Component.h"

namespace arche
{
	/**
	 * Mirrors the sprite of its owner in a wet surface, with ripples.
	 * The owner stands on its position, and the reflection starts right below that.
	 * Add this before the SpriteComponent, so that the sprite is drawn over its own reflection.
	 * A sprite that has the wet ground in it needs its reflection on top, so then it goes the other way around.
	 */
	class ReflectionComponent final : public Component
	{
	public:
		// The reflection only shows inside this part of the world
		void SetSurface(const Rect& surface) { m_Surface = surface; }

		// How visible the reflection is at the feet, from 0 to 1. It fades out from there.
		void SetStrength(float strength) { m_Strength = strength; }

		// How many pixels the ripples move the reflection to each side
		void SetRippleWidth(float width) { m_RippleWidth = width; }

		void Render() const override;
		// When its sprite gives light, so does this
		void RenderLight() const override;
		void DescribeProperties(PropertyList& properties) override;

	private:
		void Render(float strength, bool isLight) const;

		Rect m_Surface{};
		float m_Strength{ 0.4f };
		float m_RippleWidth{ 1.f };
	};
}
