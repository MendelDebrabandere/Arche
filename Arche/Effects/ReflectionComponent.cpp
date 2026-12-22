#include "Arche/Effects/ReflectionComponent.h"

#include <cmath>

#include "Arche/Core/Timer.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Rendering/Texture2D.h"
#include "Arche/Scene/GameObject.h"

using namespace arche;

void ReflectionComponent::Render() const
{
	const auto pSprite{ m_pOwner->GetComponent<SpriteComponent>() };
	if (!pSprite) return;

	constexpr float rippleSpeed{ 3.f };
	constexpr float rippleDensity{ 0.6f };
	const float time{ Time::GetInstance().GetTotal() };

	const glm::vec2 feet{ m_pOwner->GetTransform()->GetWorldPosition() };
	const float left{ feet.x + pSprite->GetRenderOffset().x };
	const SDL_Rect& frame{ pSprite->GetFrame() };

	// Draw the sprite row by row, from the feet to the head
	const int height{ static_cast<int>(-pSprite->GetRenderOffset().y) };
	for (int row{}; row < height; ++row)
	{
		const float y{ feet.y + static_cast<float>(row) };
		if (y < static_cast<float>(m_Surface.y) || y >= static_cast<float>(m_Surface.y + m_Surface.h))
			continue;

		const float ripple{ std::round(std::sin(time * rippleSpeed + y * rippleDensity) * m_RippleWidth) };
		const float fade{ 1.f - static_cast<float>(row) / static_cast<float>(height) };
		const SDL_Rect source{ frame.x, frame.y + height - 1 - row, frame.w, 1 };

		const Uint8 alpha{ static_cast<Uint8>(255.f * m_Strength * fade) };
		Renderer::GetInstance().RenderTexture(pSprite->GetTexture(), { left + ripple, y }, source, { .Tint = { 255, 255, 255, alpha } });
	}
}
