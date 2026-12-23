#include "Arche/Movement/WalkComponent.h"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include "Arche/Core/Timer.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Scene/GameObject.h"

using namespace arche;

namespace
{
	WalkDirection GetHorizontal(const glm::vec2& direction) { return direction.x > 0.f ? WalkDirection::Right : WalkDirection::Left; }
	WalkDirection GetVertical(const glm::vec2& direction) { return direction.y > 0.f ? WalkDirection::Down : WalkDirection::Up; }
}

void WalkComponent::Update()
{
	const auto pTransform{ m_pOwner->GetTransform() };
	const glm::vec2 oldPosition{ pTransform->GetWorldPosition() };

	if (m_Destination)
	{
		const glm::vec2 way{ *m_Destination - oldPosition };
		if (way != glm::vec2{})
			m_Direction = std::abs(way.x) >= std::abs(way.y) ? GetHorizontal(way) : GetVertical(way);
		Move(way);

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
		m_Direction = GetInputDirection();
		Move(m_Input);

		glm::vec2 newPosition{ pTransform->GetWorldPosition() };
		if (m_Bounds)
		{
			const glm::vec2 topLeft{ m_Bounds->x, m_Bounds->y };
			const glm::vec2 bottomRight{ m_Bounds->x + m_Bounds->w, m_Bounds->y + m_Bounds->h };
			newPosition = glm::clamp(newPosition, topLeft, bottomRight);
		}
		pTransform->SetWorldPosition(SlideAlongObstacles(oldPosition, newPosition));
	}

	const bool isWalking{ pTransform->GetWorldPosition() != oldPosition };
	Animate(isWalking);
	CountSteps(isWalking);
	m_LastInput = m_Input;
	m_Input = {};
}

bool WalkComponent::IsInBounds(const glm::vec2& position) const
{
	const SDL_FPoint point{ position.x, position.y };
	return !m_Bounds || SDL_PointInFRect(&point, &*m_Bounds);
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
	constexpr glm::vec2 normalSpeed{ 70.f, 58.f };

	m_pOwner->GetTransform()->Translate(glm::normalize(direction) * normalSpeed * m_Speed * Time::GetInstance().GetDelta());
}

WalkDirection WalkComponent::GetInputDirection() const
{
	const glm::vec2 strength{ glm::abs(m_Input) };
	if (strength.x != strength.y)
		return strength.x > strength.y ? GetHorizontal(m_Input) : GetVertical(m_Input);

	// Exactly diagonal, with two keys at once: look the way of the last one
	if (m_Input.x != m_LastInput.x)
		return GetHorizontal(m_Input);
	if (m_Input.y != m_LastInput.y)
		return GetVertical(m_Input);
	return m_Direction;
}

glm::vec2 WalkComponent::SlideAlongObstacles(const glm::vec2& from, const glm::vec2& to) const
{
	// One axis at a time, so that an obstacle on one of them doesn't stop the other
	glm::vec2 position{ from };
	for (int axis{}; axis < 2; ++axis)
	{
		glm::vec2 next{ position };
		next[axis] = to[axis];
		if (!IsBlocked(position, next))
			position = next;
	}
	return position;
}

bool WalkComponent::IsBlocked(const glm::vec2& from, const glm::vec2& to) const
{
	const auto isTouching = [this](const glm::vec2& position, const SDL_FRect& obstacle)
		{
			const glm::vec2 topLeft{ position - m_Footprint / 2.f };
			const SDL_FRect footprint{ topLeft.x, topLeft.y, m_Footprint.x, m_Footprint.y };
			return SDL_HasIntersectionF(&footprint, &obstacle) == SDL_TRUE;
		};

	// WalkTo can stop on top of an obstacle, and then it has to be possible to walk away
	return std::ranges::any_of(m_Obstacles, [&](const SDL_FRect& obstacle)
		{
			return isTouching(to, obstacle) && !isTouching(from, obstacle);
		});
}

void WalkComponent::CountSteps(bool isWalking)
{
	const float timePerStep{ static_cast<float>(m_FrameCount) * m_FrameTime / 2.f };
	m_StepTime = isWalking ? m_StepTime + Time::GetInstance().GetDelta() : 0.f;
	if (m_StepTime < timePerStep) return;

	m_StepTime -= timePerStep;
	if (m_StepHandler)
		m_StepHandler();
}

void WalkComponent::Animate(bool isWalking)
{
	if (m_ShownDirection == m_Direction && m_IsShownWalking == isWalking) return;

	m_ShownDirection = m_Direction;
	m_IsShownWalking = isWalking;

	// The first column is standing still, so a walk begins with the step after it
	const int frameCount{ isWalking ? m_FrameCount : 1 };
	const int startFrame{ std::min(1, frameCount - 1) };

	constexpr int directionCount{ 4 };
	m_pOwner->GetComponent<SpriteComponent>()->Play(
		{
			.Rows = directionCount,
			.Columns = m_FrameCount,
			.FirstFrame = static_cast<int>(m_Direction) * m_FrameCount,
			.FrameCount = frameCount,
			.StartFrame = startFrame,
			.FrameTime = m_FrameTime
		});
}
