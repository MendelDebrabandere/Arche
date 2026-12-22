#pragma once
#include "Arche/Scene/Component.h"

namespace arche
{
	/**
	 * Darkens the whole screen, for example to change to another place unseen
	 */
	class FadeComponent final : public Component
	{
	public:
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
