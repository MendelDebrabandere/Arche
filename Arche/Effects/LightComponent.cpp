#include "Arche/Effects/LightComponent.h"

#include <cmath>

#include "Arche/Core/Timer.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/GameObject.h"
#include "Arche/Scene/PropertyList.h"

using namespace arche;

void LightComponent::Update()
{
	m_Time += Time::GetInstance().GetDelta();
}

void LightComponent::Render() const
{
	constexpr float glowSize{ 0.5f };
	if (m_Glow > 0.f)
		RenderLight(m_Size * glowSize, m_Glow);
}

void LightComponent::RenderLight() const
{
	RenderLight(m_Size, 1.f);
}

void LightComponent::RenderLight(const glm::vec2& size, float strength) const
{
	// Two waves that never line up look random. The position makes sure that lamps don't flicker together.
	const glm::vec2& position{ m_pOwner->GetTransform()->GetWorldPosition() };
	const float wave{ std::sin(m_Time * 11.f + position.x) * std::sin(m_Time * 6.7f + position.x) };
	const float flicker{ 1.f - m_Flicker * (0.5f + 0.5f * wave) };

	Color color{ m_Color };
	color.a = static_cast<std::uint8_t>(static_cast<float>(color.a) * strength * flicker);
	Renderer::GetInstance().RenderLight(position, size, color);
}

void LightComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("size", m_Size);
	properties.Add("color", m_Color);
	properties.Add("glow", m_Glow);
	properties.Add("flicker", m_Flicker);
}
