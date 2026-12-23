#include "Arche/Movement/CrowdWalkerComponent.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "Arche/Movement/WalkComponent.h"
#include "Arche/Scene/GameObject.h"

using namespace arche;

void CrowdWalkerComponent::Setup(float left, float right, float direction)
{
	m_Left = left;
	m_Right = right;
	m_Direction = direction;
	m_LaneY = m_pOwner->GetTransform()->GetWorldPosition().y;
}

void CrowdWalkerComponent::Initialize()
{
	m_pWalk = m_pOwner->GetComponent<WalkComponent>();
	if (!m_pWalk)
		throw std::runtime_error("A CrowdWalkerComponent needs a WalkComponent on the same object");
}

void CrowdWalkerComponent::Update()
{
	const auto pTransform{ m_pOwner->GetTransform() };
	const glm::vec2 position{ pTransform->GetWorldPosition() };
	if (position.x > m_Right)
		pTransform->SetWorldPosition({ m_Left, m_LaneY });
	else if (position.x < m_Left)
		pTransform->SetWorldPosition({ m_Right, m_LaneY });

	// Less and less sideways when they are almost there, so that they don't go back and forth over the lane
	constexpr float turnDistance{ 12.f };
	constexpr float maxSidestep{ 0.7f };
	const float distance{ FindLane() - pTransform->GetWorldPosition().y };
	m_pWalk->Walk({ m_Direction, std::clamp(distance / turnDistance, -maxSidestep, maxSidestep) });
}

void CrowdWalkerComponent::RemoveToAvoid(const GameObject* pObject)
{
	std::erase_if(m_ToAvoid, [pObject](const GameObjectHandle& handle) { return handle.Get() == pObject; });
}

float CrowdWalkerComponent::FindLane()
{
	constexpr float lookAhead{ 38.f };
	constexpr float lookBehind{ 10.f };
	constexpr float shoulderRoom{ 14.f };

	std::erase_if(m_ToAvoid, [](const GameObjectHandle& handle) { return !handle.Get(); });

	const float x{ m_pOwner->GetTransform()->GetWorldPosition().x };
	for (const GameObjectHandle& handle : m_ToAvoid)
	{
		GameObject* pObject{ handle.Get() };
		const glm::vec2& position{ pObject->GetTransform()->GetWorldPosition() };
		const float distanceAhead{ (position.x - x) * m_Direction };
		const bool isInTheWay{ distanceAhead > -lookBehind && distanceAhead < lookAhead && std::abs(position.y - m_LaneY) < shoulderRoom };
		if (!isInTheWay) continue;

		// They choose the nearest side with room to walk once, and stay on it until they are past
		if (m_InTheWay.Get() != pObject)
		{
			m_InTheWay = handle;
			m_Side = m_LaneY < position.y ? -1.f : 1.f;
			if (!m_pWalk->IsInBounds({ x, position.y + m_Side * shoulderRoom }))
				m_Side = -m_Side;
		}
		return position.y + m_Side * shoulderRoom;
	}

	m_InTheWay = {};
	return m_LaneY;
}
