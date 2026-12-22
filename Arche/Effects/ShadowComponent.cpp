#include "Arche/Effects/ShadowComponent.h"

#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/GameObject.h"

using namespace arche;

void ShadowComponent::Render() const
{
	constexpr SDL_Color color{ 15, 8, 35, 110 };
	const glm::ivec2 position{ m_pOwner->GetTransform()->GetWorldPosition() };

	// Two overlapping bars make a small rounded shape
	const auto& renderer{ Renderer::GetInstance() };
	renderer.RenderRect({ position.x - m_Width / 2, position.y, m_Width, 2 }, color);
	renderer.RenderRect({ position.x - m_Width / 2 + 2, position.y - 1, m_Width - 4, 4 }, color);
}
