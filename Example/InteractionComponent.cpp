#include "InteractionComponent.h"

#include <cmath>
#include <glm/geometric.hpp>

#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/Panel.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Text/BitmapFont.h"
#include "Style.h"

using namespace tyche;

void InteractionComponent::Setup(const GameObject* pPlayer, float promptHeight, const std::function<bool()>& isBusy, const std::function<void()>& action)
{
	m_pPlayer = pPlayer;
	m_PromptHeight = promptHeight;
	m_IsBusy = isBusy;
	m_Action = action;
}

void InteractionComponent::Render() const
{
	if (!CanInteract()) return;

	const float bob{ std::round(std::sin(Time::GetInstance().GetTotal() * 5.f)) };
	const glm::ivec2 position{ m_pOwner->GetTransform()->GetWorldPosition() - glm::vec2{ 0.f, m_PromptHeight + bob } };
	RenderPanel({ position.x - 7, position.y - 15, 15, 15 }, style::Box);
	style::GetFont()->Render("E", { position.x - 2, position.y - 11 }, style::Box.Text);
}

void InteractionComponent::Interact() const
{
	if (CanInteract())
		m_Action();
}

bool InteractionComponent::CanInteract() const
{
	constexpr float reach{ 34.f };
	const float distance{ glm::distance(m_pPlayer->GetTransform()->GetWorldPosition(), m_pOwner->GetTransform()->GetWorldPosition()) };
	return distance < reach && !m_IsBusy();
}
