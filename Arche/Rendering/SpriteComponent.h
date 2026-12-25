#pragma once
#include <memory>
#include <optional>
#include <string>
#include <glm/vec2.hpp>

#include "Arche/Core/Rect.h"
#include "Arche/Rendering/Color.h"
#include "Arche/Rendering/SpriteAnimation.h"
#include "Arche/Rendering/Texture2D.h"
#include "Arche/Scene/Component.h"

namespace arche
{
	class SpriteComponent final : public Component
	{
	public:
		void Update() override;
		void Render() const override;
		void RenderOwnLight() const override;
		std::optional<FloatRect> GetWorldArea() const override;
		void DescribeProperties(PropertyList& properties) override;

		// Shows the whole picture, until it plays an animation
		void SetTexture(const std::string& filename);

		void Play(const SpriteAnimation& animation);
		// Goes back to the last animation of Play when this one is done
		void PlayOnce(const SpriteAnimation& animation);
		bool IsPlayingOnce() const { return m_OneTimeAnimation.has_value(); }

		// An animation that plays once goes on while the sprite is paused
		void SetPaused(bool isPaused) { m_IsPaused = isPaused; }
		void SetVisible(bool isVisible) { m_IsVisible = isVisible; }
		bool IsVisible() const { return m_IsVisible; }
		void SetFlipped(bool isFlipped) { m_IsFlipped = isFlipped; }
		bool IsFlipped() const { return m_IsFlipped; }
		void SetScale(float scale) { m_Scale = scale; }
		// How much light its own colors give, from 0 to 1. In the dark, the windows of a house stay bright with this, and its walls don't.
		void SetOwnLight(float strength) { m_OwnLight = strength; }
		float GetOwnLight() const { return m_OwnLight; }

		// What is playing now
		const SpriteAnimation& GetAnimation() const { return m_OneTimeAnimation ? *m_OneTimeAnimation : m_Animation; }

		glm::vec2 GetSize() const { return glm::vec2{ m_Frame.w, m_Frame.h } * m_Scale; }

		void SetRenderOffset(const glm::vec2& offset) { m_RenderOffset = offset; }
		const glm::vec2& GetRenderOffset() const { return m_RenderOffset; }

		// The frame that is showing right now
		const Texture2D& GetTexture() const { return *m_pTexture; }
		const Rect& GetFrame() const { return m_Frame; }

	private:
		void Render(const Color& tint) const;
		void Restart();
		void ShowFrame(int index);

		std::shared_ptr<Texture2D> m_pTexture{};

		SpriteAnimation m_Animation{};
		std::optional<SpriteAnimation> m_OneTimeAnimation{};
		int m_FrameIndex{};
		float m_FrameTime{}; // How long the frame has been showing
		Rect m_Frame{};

		bool m_IsPaused{};
		bool m_IsVisible{ true };
		bool m_IsFlipped{};
		float m_Scale{ 1.f };
		float m_OwnLight{};
		glm::vec2 m_RenderOffset{};
	};
}
