#include "Tyche/Scene/Component.h"
#include "Tyche/Scene/GameObject.h"

tyche::GameObject* tyche::Component::GetOwner() const
{
	return m_pOwner;
}

void tyche::Component::SetOwner(GameObject* pParent)
{
	m_pOwner = pParent;
}