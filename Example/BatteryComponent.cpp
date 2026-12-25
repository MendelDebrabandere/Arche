#include "BatteryComponent.h"

#include <algorithm>
#include <cmath>

#include "Tyche/Core/Timer.h"
#include "Tyche/Effects/ParticleComponent.h"
#include "Tyche/Events/EventQueue.h"
#include "Tyche/Input/InputManager.h"
#include "Tyche/Physics/ColliderComponent.h"
#include "Tyche/Rendering/SpriteComponent.h"
#include "Tyche/Scene/GameObject.h"

using namespace tyche;

void BatteryComponent::Update()
{
	const auto pTransform{ m_pOwner->GetTransform() };
	const float bob{ std::sin(Time::GetInstance().GetTotal() * 3.f + pTransform->GetWorldPosition().x) * 2.f };
	m_pOwner->GetComponent<SpriteComponent>()->SetRenderOffset({ 0.f, bob });

	if (!m_pOwner->GetParent()) return;

	// The position is relative to the collector now, so it only has to move to its own spot
	constexpr float speed{ 8.f };
	const glm::vec2 spot{ -10.f + static_cast<float>(m_Slot) * 10.f, -20.f };
	const glm::vec2 toSpot{ spot - pTransform->GetLocalPosition() };
	pTransform->Translate(toSpot * std::min(speed * Time::GetInstance().GetDelta(), 1.f));
}

void BatteryComponent::Collect(GameObject* pCollector, int slot)
{
	m_Slot = slot;
	m_pOwner->GetComponent<ParticleComponent>()->Burst(18);
	InputManager::GetInstance().StartRumble({ .Heavy = 0.2f, .Light = 0.5f, .Seconds = 0.15f });
	m_pOwner->RemoveComponent<ColliderComponent>();
	m_pOwner->SetParent(pCollector);
	EventQueue::GetInstance().SendEvent({ CollectedEvent });
}
