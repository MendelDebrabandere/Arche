#include "Tyche/Movement/GlideComponent.h"

#include <algorithm>
#include <glm/common.hpp>

#include "Tyche/Core/Timer.h"
#include "Tyche/Scene/GameObject.h"

using namespace tyche;

void GlideComponent::GlideTo(const glm::vec2& position, float seconds, Ease ease)
{
	m_Start = m_pOwner->GetTransform()->GetWorldPosition();
	m_Destination = position;
	m_Time = 0.f;
	m_Duration = seconds;
	m_Ease = ease;

	if (seconds <= 0.f)
		m_pOwner->GetTransform()->SetWorldPosition(position);
}

void GlideComponent::Update()
{
	if (m_Time >= m_Duration) return;

	m_Time = std::min(m_Time + Time::GetInstance().GetDelta(), m_Duration);
	m_pOwner->GetTransform()->SetWorldPosition(glm::mix(m_Start, m_Destination, GetEased(m_Ease, m_Time / m_Duration)));
}
