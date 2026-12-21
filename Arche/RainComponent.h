#pragma once
#include <random>
#include <vector>
#include <SDL_rect.h>

#include "Component.h"

namespace arche
{
	/**
	 * Rain that falls on the ground and splashes.
	 * The drops are an object pool: a drop that is done splashing falls again from the top.
	 */
	class RainComponent final : public Component
	{
	public:
		RainComponent() = default;
		~RainComponent() override = default;

		RainComponent(const RainComponent& other) = delete;
		RainComponent(RainComponent&& other) = delete;
		RainComponent& operator=(const RainComponent& other) = delete;
		RainComponent& operator=(RainComponent&& other) = delete;

		// The rain falls from the top of the world and lands somewhere on the ground
		void Start(const SDL_FRect& ground, int dropCount);

		void Update() override;
		void Render() const override;

	private:
		struct Drop
		{
			float x{};
			float y{};
			float speed{};
			float groundY{};
			float splashTime{};
		};

		void Respawn(Drop& drop);
		float GetRandom(float min, float max);

		SDL_FRect m_Ground{};
		std::vector<Drop> m_Drops{};
		std::minstd_rand m_Random{ std::random_device{}() };
	};
}
