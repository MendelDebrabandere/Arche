#include "GlideComponent.h"

#include <algorithm>

#include "GameObject.h"
#include "Timer.h"

using namespace arche;

void GlideComponent::GlideTo(const glm::vec2& position, float seconds)
{
	m_Destination = position;
	m_TimeLeft = seconds;
}

void GlideComponent::Update()
{
	if (m_TimeLeft <= 0.f) return;

	const auto pTransform{ m_pOwner->GetTransform() };
	const float delta{ std::min(Time::GetInstance().GetDelta(), m_TimeLeft) };
	pTransform->Translate((m_Destination - pTransform->GetWorldPosition()) * delta / m_TimeLeft);
	m_TimeLeft -= delta;
}
