#pragma once
#include <random>
#include <vector>

#include "Arche/Core/Rect.h"

#include "Arche/Scene/Component.h"

namespace arche
{
	/**
	 * Rain that falls on the ground and splashes.
	 * The drops are an object pool: a drop that is done splashing falls again from the top.
	 */
	class RainComponent final : public Component
	{
	public:
		// The rain falls from the top of the world and lands somewhere on the ground
		void Start(const FloatRect& ground, int dropCount);
		// No new drops fall, but the ones in the air still land
		void Stop() { m_IsRaining = false; }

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

		FloatRect m_Ground{};
		std::vector<Drop> m_Drops{};
		bool m_IsRaining{};
		std::minstd_rand m_Random{ std::random_device{}() };
	};
}
