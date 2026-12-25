#include "Tyche/Scene/CameraComponent.h"

#include <glm/common.hpp>

#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/PropertyList.h"
#include "Tyche/Scene/Scene.h"

using namespace tyche;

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
