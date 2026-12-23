#include "Arche/Scene/CameraComponent.h"

#include <glm/common.hpp>

#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/GameObject.h"
#include "Arche/Scene/PropertyList.h"
#include "Arche/Scene/Scene.h"

using namespace arche;

void CameraComponent::Update()
{
	const glm::vec2 screenSize{ Renderer::GetInstance().GetResolution() };
	const glm::vec2 centered{ m_pOwner->GetTransform()->GetWorldPosition() - screenSize / 2.f };
	const glm::vec2 furthest{ glm::max(m_WorldSize - screenSize, glm::vec2{}) };

	m_pOwner->GetScene()->GetCamera().Follow(glm::clamp(centered, glm::vec2{}, furthest), m_Speed);
}

void CameraComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("world_size", m_WorldSize);
	properties.Add("speed", m_Speed);
}
