#include "ReflectionComponent.h"

#include <cmath>

#include "GameObject.h"
#include "Renderer.h"
#include "SpriteComponent.h"
#include "Texture2D.h"
#include "Timer.h"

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
	SDL_Texture* pTexture{ pSprite->GetTexture().GetSDLTexture() };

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

		SDL_SetTextureAlphaMod(pTexture, static_cast<Uint8>(255.f * m_Strength * fade));
		Renderer::GetInstance().RenderTexture(pSprite->GetTexture(), left + ripple, y, static_cast<float>(frame.w), 1.f, &source);
	}

	// Other sprites can use the same texture
	SDL_SetTextureAlphaMod(pTexture, 255);
}
