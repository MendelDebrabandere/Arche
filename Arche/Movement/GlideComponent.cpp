#include "Arche/Movement/GlideComponent.h"

#include <algorithm>

#include "Arche/Core/Timer.h"
#include "Arche/Scene/GameObject.h"

using namespace arche;

void GlideComponent::GlideTo(const glm::vec2& position, float seconds)
{
	m_Destination = position;
	m_TimeLeft = seconds;

	if (seconds <= 0.f)
		m_pOwner->GetTransform()->SetWorldPosition(position);
}

void GlideComponent::Update()
{
	if (m_TimeLeft <= 0.f) return;

	const auto pTransform{ m_pOwner->GetTransform() };
	const float delta{ std::min(Time::GetInstance().GetDelta(), m_TimeLeft) };
	pTransform->Translate((m_Destination - pTransform->GetWorldPosition()) * delta / m_TimeLeft);
	m_TimeLeft -= delta;
}
