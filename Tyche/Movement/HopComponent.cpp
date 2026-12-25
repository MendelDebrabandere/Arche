#include "Tyche/Movement/HopComponent.h"

#include <cmath>

#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/SpriteComponent.h"
#include "Tyche/Scene/GameObject.h"

using namespace tyche;

void HopComponent::Hop(float height, float seconds)
{
	// One jump at a time
	if (m_IsHopping) return;

	m_GroundOffset = m_pOwner->GetComponent<SpriteComponent>()->GetRenderOffset();
	m_Height.Start(0.f, height, seconds, Ease::Hop);
	m_IsHopping = true;
}

void HopComponent::Update()
{
	if (!m_IsHopping) return;

	m_Height.Update(Time::GetInstance().GetDelta());
	m_IsHopping = !m_Height.IsDone();
	const float height{ m_IsHopping ? std::round(m_Height.Get()) : 0.f };
	m_pOwner->GetComponent<SpriteComponent>()->SetRenderOffset(m_GroundOffset - glm::vec2{ 0.f, height });
}
