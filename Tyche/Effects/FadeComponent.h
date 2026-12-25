#pragma once
#include <memory>
#include <string>

#include "Tyche/Scene/Component.h"

namespace tyche
{
	class WipePattern;

	/**
	 * Darkens the whole screen, for example to change to another place unseen
	 */
	class FadeComponent final : public Component
	{
	public:
		FadeComponent();
		~FadeComponent() override;

		// Goes from the current darkness to this one. 0 shows everything and 1 is black.
		void FadeTo(float darkness, float seconds);
		bool IsDone() const { return m_Darkness == m_Target; }

		// From now on, the black closes and opens in the shape of this picture, see WipePattern. Without a name, the whole
		// screen gets darker at once again.
		void SetPattern(const std::string& file);

		void Update() override;
		void Render() const override;

	private:
		std::string m_PatternFile{};
		std::unique_ptr<WipePattern> m_pPattern{};
		float m_Darkness{};
		float m_Target{};
		float m_Speed{};
	};
}
