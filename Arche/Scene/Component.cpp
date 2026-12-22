#include "Arche/Scene/Component.h"
#include "Arche/Scene/GameObject.h"

arche::GameObject* arche::Component::GetOwner() const
{
	return m_pOwner;
}

void arche::Component::SetOwner(GameObject* pParent)
{
	m_pOwner = pParent;
}