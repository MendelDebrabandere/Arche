#include "Cellar.h"

#include "Arche/Core/ResourceManager.h"
#include "Arche/Effects/LightComponent.h"
#include "Arche/Physics/ColliderComponent.h"
#include "Arche/Physics/PhysicsComponent.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Rendering/TextureComponent.h"
#include "Arche/Scene/Scene.h"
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
	m_pScene->CreateGameObject()->AddComponent<TextureComponent>()->SetTexture(ResourceManager::GetInstance().LoadTexture("cellar.png"));
	m_pScene->SetAmbientLight({ 80, 75, 125, 255 });

	AddWall({ 0.f, 240.f }, { 480.f, 32.f }, false);
	AddWall({ 0.f, -32.f }, { 16.f, 272.f }, false);
	AddWall({ 464.f, -32.f }, { 16.f, 272.f }, false);
	AddWall({ 144.f, 192.f }, { 64.f, 16.f }, true);
	AddWall({ 256.f, 144.f }, { 64.f, 16.f }, true);
	AddWall({ 368.f, 96.f }, { 80.f, 16.f }, true);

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
}

void Cellar::AddWall(const glm::vec2& position, const glm::vec2& size, bool isPlatform)
{
	GameObject* pWall{ m_pScene->CreateGameObject() };
	pWall->GetTransform()->SetLocalPosition(position);
	pWall->AddComponent<ColliderComponent>()->SetSize(size);

	const auto pPhysics{ pWall->AddComponent<PhysicsComponent>() };
	pPhysics->SetPhysicsSettings(false, true, true);
	pPhysics->SetPlatform(isPlatform);

	// The tiles are children, so they are always where the wall is
	const auto pMoss{ ResourceManager::GetInstance().LoadTexture("moss.png") };
	const auto pStone{ ResourceManager::GetInstance().LoadTexture("stone.png") };
	const glm::vec2 tileSize{ pStone->GetSize() };
	for (float y{}; y < size.y; y += tileSize.y)
	{
		for (float x{}; x < size.x; x += tileSize.x)
		{
			GameObject* pTile{ pWall->CreateGameObject() };
			pTile->GetTransform()->SetLocalPosition(x, y);
			pTile->AddComponent<TextureComponent>()->SetTexture(y == 0.f ? pMoss : pStone);
		}
	}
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
