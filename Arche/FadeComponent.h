#pragma once
#include "Component.h"

namespace arche
{
	/**
	 * Darkens the whole screen, for example to change to another place unseen
	 */
	class FadeComponent final : public Component
	{
	public:
		FadeComponent() = default;
		~FadeComponent() override = default;

		FadeComponent(const FadeComponent& other) = delete;
		FadeComponent(FadeComponent&& other) = delete;
		FadeComponent& operator=(const FadeComponent& other) = delete;
		FadeComponent& operator=(FadeComponent&& other) = delete;

		// Goes from the current darkness to this one. 0 shows everything and 1 is black.
		void FadeTo(float darkness, float seconds);
		bool IsDone() const { return m_Darkness == m_Target; }

		void Update() override;
		void Render() const override;

	private:
		float m_Darkness{};
		float m_Target{};
		float m_Speed{};
	};
}
