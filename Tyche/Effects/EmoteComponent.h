#pragma once
#include <memory>
#include <string>

#include "Tyche/Core/Tween.h"
#include "Tyche/Core/Rect.h"
#include "Tyche/Scene/Component.h"

namespace tyche
{
	class Texture2D;

	/**
	 * A small picture that pops up for a moment, such as a bubble above someone's head. It stays bright in the dark.
	 */
	class EmoteComponent final : public Component
	{
	public:
		// The picture has all the emotes next to each other
		void SetTexture(const std::string& file, int count);
		// How far above the object the bottom of the picture is
		void SetHeight(float height) { m_Height = height; }
		void Show(int index, float seconds = 1.2f);
		bool IsShown() const { return m_TimeLeft > 0.f; }

		void Update() override;
		void Render() const override;
		void RenderOwnLight() const override;

	private:
		// Where it is right now, while it pops up
		Rect GetArea() const;

		std::shared_ptr<Texture2D> m_pTexture{};
		int m_Count{ 1 };
		float m_Height{};
		int m_Index{};
		float m_TimeLeft{};
		Tween m_Scale{};
	};
}
