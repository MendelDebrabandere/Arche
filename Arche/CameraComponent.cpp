#include "CameraComponent.h"

#include <glm/common.hpp>

#include "GameObject.h"
#include "Renderer.h"
#include "Scene.h"

using namespace arche;

void CameraComponent::Update()
{
	const glm::vec2 screenSize{ Renderer::GetInstance().GetResolution() };
	const glm::vec2 centered{ m_pOwner->GetTransform()->GetWorldPosition() - screenSize / 2.f };
	const glm::vec2 furthest{ glm::max(m_WorldSize - screenSize, glm::vec2{}) };

	m_pOwner->GetScene()->SetCameraPosition(glm::clamp(centered, glm::vec2{}, furthest));
}
