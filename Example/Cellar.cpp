#include "Cellar.h"

#include "Arche/Core/ResourceManager.h"
#include "Arche/Effects/LightComponent.h"
#include "Arche/Effects/ParticleComponent.h"
#include "Arche/Physics/ColliderComponent.h"
#include "Arche/Physics/PhysicsComponent.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Scene/SceneFile.h"
#include "Arche/Scene/SceneManager.h"
#include "BatteryComponent.h"
#include "BatteryCounterComponent.h"
#include "Controls.h"
#include "InteractionComponent.h"
#include "PlatformerComponent.h"
#include "TransitionComponent.h"

using namespace arche;

Cellar::Cellar(const std::function<void()>& onLeave)
	: m_pScene{ SceneManager::GetInstance().CreateScene("Cellar") }
{
	LoadScene(*m_pScene, ResourceManager::GetInstance().GetFullPath("cellar.scene"));

	AddPlayer();
	AddDoor(onLeave);
	AddBattery({ 171.f, 164.f });
	AddBattery({ 283.f, 116.f });
	AddBattery({ 420.f, 68.f });

	GameObject* pInterface{ m_pScene->CreateGameObject() };
	pInterface->SetRenderLayer(RenderLayer::Interface);
	pInterface->AddComponent<BatteryCounterComponent>();
	m_pTransition = pInterface->AddComponent<TransitionComponent>();
}

void Cellar::Enter()
{
	SceneManager::GetInstance().SetActiveScene(m_pScene);
	m_pTransition->Enter();

	controls::Reset();
	controls::OnHold({ Key::Left, Key::A }, [this] { m_pPlayer->Run(-1.f); });
	controls::OnHold({ Key::Right, Key::D }, [this] { m_pPlayer->Run(1.f); });
	controls::OnPress({ Key::Up, Key::W, Key::Space }, [this] { m_pPlayer->Jump(); });
	controls::OnPress({ Key::E }, [this] { m_pDoor->Interact(); });
}

void Cellar::AddLight(GameObject* pParent, const glm::vec2& position, const glm::vec2& size, const Color& color) const
{
	GameObject* pLight{ pParent->CreateGameObject() };
	pLight->GetTransform()->SetLocalPosition(position);

	const auto pComponent{ pLight->AddComponent<LightComponent>() };
	pComponent->SetSize(size);
	pComponent->SetColor(color);
	pComponent->SetGlow(0.15f);
	pComponent->SetFlicker(0.15f);
	pComponent->SetShadows(1.f);
}

void Cellar::AddBattery(const glm::vec2& position)
{
	GameObject* pBattery{ m_pScene->CreateGameObject() };
	pBattery->SetRenderLayer(RenderLayer::World);
	pBattery->GetTransform()->SetLocalPosition(position);

	const auto pSprite{ pBattery->AddComponent<SpriteComponent>() };
	pSprite->SetTexture("battery.png");
	pSprite->Play({ .Columns = 2, .FrameTime = 0.35f });

	pBattery->AddComponent<ColliderComponent>()->SetSize(pSprite->GetSize());
	pBattery->AddComponent<BatteryComponent>();
	pBattery->AddComponent<ParticleComponent>()->SetStyle({ .Rate = 0.f, .Life = 0.7f, .Area = { 6.f, 10.f }, .Velocity = { 0.f, -30.f },
		.Spread = { 60.f, 50.f }, .Acceleration = { 0.f, 160.f }, .StartSize = 2.f, .StartColor = { 255, 236, 150, 255 }, .EndColor = { 255, 130, 50, 120 }, .IsGlowing = true });
	AddLight(pBattery, pSprite->GetSize() / 2.f, { 110.f, 110.f }, { 255, 190, 90, 220 });
}

void Cellar::AddPlayer()
{
	GameObject* pPlayer{ m_pScene->CreateGameObject() };
	pPlayer->SetRenderLayer(RenderLayer::Foreground);
	pPlayer->GetTransform()->SetLocalPosition(60.f, 220.f);

	const auto pSprite{ pPlayer->AddComponent<SpriteComponent>() };
	pSprite->SetTexture("robot.png");
	pSprite->SetRenderOffset({ -4.f, -4.f });

	const auto pCollider{ pPlayer->AddComponent<ColliderComponent>() };
	pCollider->SetSize({ 10.f, 20.f });
	pCollider->SetBlockingLight(true);
	pCollider->SetOverlapFunction([this](const GameObject* pObject) { Collect(pObject); });

	pPlayer->AddComponent<PhysicsComponent>();
	AddLight(pPlayer, { 5.f, 8.f }, { 170.f, 170.f }, { 150, 220, 255, 170 });
	m_pPlayer = pPlayer->AddComponent<PlatformerComponent>();
}

void Cellar::AddDoor(const std::function<void()>& onLeave)
{
	GameObject* pDoor{ m_pScene->CreateGameObject() };
	pDoor->GetTransform()->SetLocalPosition(56.f, 240.f);

	const auto pSprite{ pDoor->AddComponent<SpriteComponent>() };
	pSprite->SetTexture("door.png");
	pSprite->SetRenderOffset({ -pSprite->GetSize().x / 2.f, -pSprite->GetSize().y });

	AddLight(pDoor, { 0.f, -18.f }, { 200.f, 150.f }, { 255, 220, 150, 230 });

	m_pDoor = pDoor->AddComponent<InteractionComponent>();
	m_pDoor->Setup(m_pPlayer->GetOwner(), 38.f, [this] { return m_pTransition->IsBusy(); }, [this, onLeave] { m_pTransition->Leave(onLeave); });
}

void Cellar::Collect(const GameObject* pObject)
{
	if (const auto pBattery{ pObject->GetComponent<BatteryComponent>() })
		pBattery->Collect(m_pPlayer->GetOwner(), m_CollectedCount++);
}
