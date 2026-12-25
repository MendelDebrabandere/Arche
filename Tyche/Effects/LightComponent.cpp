#include "Tyche/Effects/LightComponent.h"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include "Tyche/Core/Timer.h"
#include "Tyche/Physics/ColliderComponent.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/PropertyList.h"
#include "Tyche/Scene/Scene.h"

using namespace tyche;

void LightComponent::Update()
{
	m_Time += Time::GetInstance().GetDelta();
}

void LightComponent::Render() const
{
	constexpr float glowSize{ 0.5f };
	if (m_Glow > 0.f)
		Renderer::GetInstance().RenderLight(m_pOwner->GetTransform()->GetWorldPosition(), m_Size * glowSize, GetColor(m_Glow));
}

void LightComponent::RenderLight() const
{
	const auto& renderer{ Renderer::GetInstance() };
	const glm::vec2& position{ m_pOwner->GetTransform()->GetWorldPosition() };
	if (m_ShadowStrength > 0.f)
		renderer.RenderLight(position, m_Size, GetColor(1.f), FindShadows(), m_ShadowStrength);
	else
		renderer.RenderLight(position, m_Size, GetColor(1.f));
}

Color LightComponent::GetColor(float strength) const
{
	// Two waves that never line up look random. The position makes sure that lamps don't flicker together.
	const glm::vec2& position{ m_pOwner->GetTransform()->GetWorldPosition() };
	const float wave{ std::sin(m_Time * 11.f + position.x) * std::sin(m_Time * 6.7f + position.x) };
	const float flicker{ 1.f - m_Flicker * (0.5f + 0.5f * wave) };

	Color color{ m_Color };
	color.a = static_cast<std::uint8_t>(static_cast<float>(color.a) * strength * flicker);
	return color;
}

// Behind each side of a box that faces away from the lamp, the shadow goes on until far past the light.
// The box itself stays lit, because otherwise nobody would see the front of a wall.
std::vector<Quad> LightComponent::FindShadows() const
{
	const glm::vec2& lamp{ m_pOwner->GetTransform()->GetWorldPosition() };
	const glm::vec2 topLeft{ lamp - m_Size / 2.f };
	const float farAway{ 10.f * glm::max(m_Size.x, m_Size.y) };
	const auto moveAway = [&](const glm::vec2& corner) { return corner + glm::normalize(corner - lamp) * farAway; };

	// A lamp shines out of whatever it is in, such as someone who carries it
	std::vector<FloatRect> boxes{};
	for (const ColliderComponent* pCollider : m_pOwner->GetScene()->GetCollisionGrid().FindIn({ topLeft.x, topLeft.y, m_Size.x, m_Size.y }))
	{
		if (pCollider->IsBlockingLight() && !pCollider->GetBox().Contains(lamp))
			boxes.push_back(pCollider->GetBox());
	}

	std::vector<Quad> shadows{};
	for (const FloatRect& box : boxes)
	{
		const auto addShadow = [&](const glm::vec2& start, const glm::vec2& end, const glm::vec2& outside)
			{
				// Light never reaches a side that is against another box, so that side doesn't darken the other box
				const glm::vec2 first{ glm::mix(start, end, 0.01f) + outside };
				const glm::vec2 last{ glm::mix(start, end, 0.99f) + outside };
				const auto coversSide = [&](const FloatRect& other) { return other.Contains(first) && other.Contains(last); };
				if (std::ranges::none_of(boxes, coversSide))
					shadows.push_back({ start, end, moveAway(end), moveAway(start) });
			};

		const float right{ box.x + box.w };
		const float bottom{ box.y + box.h };
		if (lamp.x > box.x) addShadow({ box.x, box.y }, { box.x, bottom }, { -1.f, 0.f });
		if (lamp.x < right) addShadow({ right, box.y }, { right, bottom }, { 1.f, 0.f });
		if (lamp.y > box.y) addShadow({ box.x, box.y }, { right, box.y }, { 0.f, -1.f });
		if (lamp.y < bottom) addShadow({ box.x, bottom }, { right, bottom }, { 0.f, 1.f });
	}
	return shadows;
}

void LightComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("size", m_Size);
	properties.Add("color", m_Color);
	properties.Add("glow", m_Glow);
	properties.Add("flicker", m_Flicker);
	properties.Add("shadows", m_ShadowStrength);
}
