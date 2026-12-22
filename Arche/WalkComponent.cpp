#include "WalkComponent.h"

#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include "GameObject.h"
#include "SpriteComponent.h"
#include "Timer.h"

using namespace arche;

void WalkComponent::Update()
{
	const auto pTransform{ m_pOwner->GetTransform() };
	const glm::vec2 oldPosition{ pTransform->GetWorldPosition() };

	if (m_Destination)
	{
		Move(*m_Destination - oldPosition);

		// Stop exactly on the destination instead of walking past it
		const glm::vec2 step{ pTransform->GetWorldPosition() - oldPosition };
		if (glm::length(step) >= glm::distance(oldPosition, *m_Destination))
		{
			pTransform->SetWorldPosition(*m_Destination);
			m_Destination.reset();
		}
	}
	else if (m_Input != glm::vec2{})
	{
		Move(m_Input);

		const glm::vec2 topLeft{ m_Bounds.x, m_Bounds.y };
		const glm::vec2 bottomRight{ m_Bounds.x + m_Bounds.w, m_Bounds.y + m_Bounds.h };
		pTransform->SetWorldPosition(glm::clamp(pTransform->GetWorldPosition(), topLeft, bottomRight));
	}

	Animate(pTransform->GetWorldPosition() != oldPosition);
	m_Input = {};
}

void WalkComponent::Face(WalkDirection direction)
{
	m_Direction = direction;
	Animate(false);
}

void WalkComponent::SetAnimation(int frameCount, float frameTime)
{
	m_FrameCount = frameCount;
	m_FrameTime = frameTime;
}

void WalkComponent::Move(const glm::vec2& direction)
{
	if (direction == glm::vec2{}) return;

	// The world is seen at an angle, so walking up or down covers less of the screen
	constexpr glm::vec2 speed{ 70.f, 58.f };

	m_pOwner->GetTransform()->Translate(glm::normalize(direction) * speed * Time::GetInstance().GetDelta());

	if (std::abs(direction.x) >= std::abs(direction.y))
		m_Direction = direction.x > 0.f ? WalkDirection::Right : WalkDirection::Left;
	else
		m_Direction = direction.y > 0.f ? WalkDirection::Down : WalkDirection::Up;
}

void WalkComponent::Animate(bool isWalking)
{
	if (m_ShownDirection == m_Direction && m_IsShownWalking == isWalking) return;

	m_ShownDirection = m_Direction;
	m_IsShownWalking = isWalking;

	constexpr int directionCount{ 4 };
	const int firstFrame{ static_cast<int>(m_Direction) * m_FrameCount };
	const int lastFrame{ firstFrame + (isWalking ? m_FrameCount : 1) };
	m_pOwner->GetComponent<SpriteComponent>()->SetAnimVariables(directionCount, m_FrameCount, m_FrameTime, firstFrame, lastFrame);
}
