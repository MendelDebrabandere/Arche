#pragma once
#include <SDL_rect.h>

#include "Component.h"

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
		ReflectionComponent() = default;
		~ReflectionComponent() override = default;

		ReflectionComponent(const ReflectionComponent& other) = delete;
		ReflectionComponent(ReflectionComponent&& other) = delete;
		ReflectionComponent& operator=(const ReflectionComponent& other) = delete;
		ReflectionComponent& operator=(ReflectionComponent&& other) = delete;

		// The reflection only shows inside this part of the world
		void SetSurface(const SDL_Rect& surface) { m_Surface = surface; }

		// How visible the reflection is at the feet, from 0 to 1. It fades out from there.
		void SetStrength(float strength) { m_Strength = strength; }

		// How many pixels the ripples move the reflection to each side
		void SetRippleWidth(float width) { m_RippleWidth = width; }

		void Render() const override;

	private:
		SDL_Rect m_Surface{};
		float m_Strength{ 0.4f };
		float m_RippleWidth{ 1.f };
	};
}
