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

	m_pWalk->Walk({ m_Direction, GetSidestep() });
}

float CrowdWalkerComponent::GetSidestep() const
{
	constexpr float lookAhead{ 34.f };
	constexpr float shoulderRoom{ 13.f };

	const glm::vec2 position{ m_pOwner->GetTransform()->GetWorldPosition() };
	for (const GameObject* pObject : m_pToAvoid)
	{
		const glm::vec2 offset{ pObject->GetTransform()->GetWorldPosition() - position };
		const float distanceAhead{ offset.x * m_Direction };
		if (distanceAhead > -shoulderRoom && distanceAhead < lookAhead && std::abs(offset.y) < shoulderRoom)
			return offset.y > 0.f ? -0.7f : 0.7f;
	}

	// Slowly back to where they were walking
	constexpr float returnDistance{ 20.f };
	return std::clamp((m_LaneY - position.y) / returnDistance, -0.4f, 0.4f);
}
