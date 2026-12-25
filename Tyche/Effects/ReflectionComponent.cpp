#include "Tyche/Effects/ReflectionComponent.h"

#include <algorithm>
#include <cmath>

#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Rendering/SpriteComponent.h"
#include "Tyche/Rendering/Texture2D.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/PropertyList.h"

using namespace tyche;

void ReflectionComponent::Render() const
{
	Render(1.f);
}

void ReflectionComponent::RenderOwnLight() const
{
	if (const auto pSprite{ m_pOwner->GetComponent<SpriteComponent>() })
		Render(pSprite->GetOwnLight());
}

void ReflectionComponent::Render(float brightness) const
{
	const auto pSprite{ m_pOwner->GetComponent<SpriteComponent>() };
	if (!pSprite || !pSprite->IsVisible()) return;

	constexpr float rippleSpeed{ 3.f };
	constexpr float rippleDensity{ 0.6f };
	const float time{ Time::GetInstance().GetTotal() };

	const glm::vec2 feet{ m_pOwner->GetTransform()->GetWorldPosition() };
	const float left{ feet.x + pSprite->GetRenderOffset().x };
	const Rect& frame{ pSprite->GetFrame() };

	// Draw the sprite row by row, from the feet to the head
	const auto grey{ static_cast<std::uint8_t>(255.f * brightness) };
	const int height{ static_cast<int>(-pSprite->GetRenderOffset().y) };
	for (int row{}; row < height; ++row)
	{
		const float y{ feet.y + static_cast<float>(row) };
		if (y < static_cast<float>(m_Surface.y) || y >= static_cast<float>(m_Surface.y + m_Surface.h))
			continue;

		const float ripple{ std::round(std::sin(time * rippleSpeed + y * rippleDensity) * m_RippleWidth) };
		const float fade{ 1.f - static_cast<float>(row) / static_cast<float>(height) };
		// Cut off what sticks out at the sides
		const int x{ static_cast<int>(std::floor(left + ripple)) };
		const int hiddenLeft{ std::max(m_Surface.x - x, 0) };
		const int hiddenRight{ std::max(x + frame.w - (m_Surface.x + m_Surface.w), 0) };
		if (hiddenLeft + hiddenRight >= frame.w) continue;

		// A flipped sprite shows the other side of its frame there
		const int hiddenInFrame{ pSprite->IsFlipped() ? hiddenRight : hiddenLeft };
		const Rect source{ frame.x + hiddenInFrame, frame.y + height - 1 - row, frame.w - hiddenLeft - hiddenRight, 1 };

		const std::uint8_t alpha{ static_cast<std::uint8_t>(255.f * m_Strength * fade) };
		Renderer::GetInstance().RenderTexture(pSprite->GetTexture(), { x + hiddenLeft, y }, source,
			{ .Tint = { grey, grey, grey, alpha }, .IsFlipped = pSprite->IsFlipped() });
	}
}

void ReflectionComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("surface", m_Surface);
	properties.Add("strength", m_Strength);
	properties.Add("ripple_width", m_RippleWidth);
}
