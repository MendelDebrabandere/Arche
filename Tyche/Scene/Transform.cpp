#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/Transform.h"

using namespace tyche;

void Transform::SetWorldPosition(float x, float y)
{
	const glm::vec2& worldPos{ GetWorldPosition() };

	SetLocalPosition(m_LocalPosition.x + (x - worldPos.x),
					m_LocalPosition.y + (y - worldPos.y));
}

void Transform::SetWorldPosition(const glm::vec2& position)
{
	SetWorldPosition(position.x, position.y);
}

const glm::vec2& Transform::GetWorldPosition()
{
	if (m_HasChanged) UpdateWorldPosition();

	return m_WorldPosition;
}

void Transform::SetLocalPosition(float x, float y)
{
	m_LocalPosition.x = x;
	m_LocalPosition.y = y;

	EnableChangedFlag();
}

void Transform::SetLocalPosition(const glm::vec2& position)
{
	SetLocalPosition(position.x, position.y);
}

void Transform::UpdateWorldPosition()
{
	m_HasChanged = false;

	const GameObject* pParent{ m_pOwner->GetParent() };
	m_WorldPosition = pParent ? pParent->GetTransform()->GetWorldPosition() + m_LocalPosition : m_LocalPosition;
}

void Transform::Translate(float x, float y)
{
	SetLocalPosition(m_LocalPosition.x + x,
					m_LocalPosition.y + y);
}

void Transform::Translate(glm::vec2 vec)
{
	Translate(vec.x, vec.y);
}

void Transform::EnableChangedFlag()
{
	m_HasChanged = true;

	// The world position of the children depends on this one
	for (const auto& pChild : m_pOwner->GetChildren())
	{
		pChild->GetTransform()->EnableChangedFlag();
	}
}
