#include "Tyche/Effects/ShadowComponent.h"

#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/PropertyList.h"

using namespace tyche;

void ShadowComponent::Render() const
{
	constexpr Color color{ 15, 8, 35, 110 };
	const glm::ivec2 position{ m_pOwner->GetTransform()->GetWorldPosition() };

	// Two overlapping bars make a small rounded shape
	const auto& renderer{ Renderer::GetInstance() };
	renderer.RenderRect({ position.x - m_Width / 2, position.y, m_Width, 2 }, color);
	renderer.RenderRect({ position.x - m_Width / 2 + 2, position.y - 1, m_Width - 4, 4 }, color);
}

void ShadowComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("width", m_Width);
}
