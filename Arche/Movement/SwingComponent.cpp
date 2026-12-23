#include "Arche/Movement/SwingComponent.h"

#include <cmath>
#include <numbers>
#include <glm/common.hpp>

#include "Arche/Core/Timer.h"
#include "Arche/Scene/GameObject.h"

using namespace arche;

void SwingComponent::Swing(const glm::vec2& start, const glm::vec2& end, float seconds)
{
	m_Start = start;
	m_End = end;
	m_Time = 0.f;
	m_Period = seconds;
	m_pOwner->GetTransform()->SetWorldPosition(start);
}

void SwingComponent::Update()
{
	m_Time = std::fmod(m_Time + Time::GetInstance().GetDelta(), m_Period);

	const float angle{ m_Time / m_Period * 2.f * std::numbers::pi_v<float> };
	m_pOwner->GetTransform()->SetWorldPosition(glm::mix(m_Start, m_End, 0.5f - 0.5f * std::cos(angle)));
}
