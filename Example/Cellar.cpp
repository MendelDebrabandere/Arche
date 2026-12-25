#include "Cellar.h"

#include "Arche/Core/ResourceManager.h"
#include "Arche/Physics/ColliderComponent.h"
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
	LoadScene(*m_pScene, ResourceManager::GetInstance().GetFullPath(SceneFile));

	AddPlayer();
	AddDoor(onLeave);
	for (GameObject* pBattery : m_pScene->FindAll("battery"))
		pBattery->AddComponent<BatteryComponent>();

	GameObject* pInterface{ m_pScene->CreateGameObject() };
	pInterface->SetName("interface");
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

void Cellar::AddPlayer()
{
	GameObject* pPlayer{ m_pScene->Find("robot") };
	pPlayer->GetComponent<ColliderComponent>()->SetOverlapFunction([this](const GameObject* pObject) { Collect(pObject); });
	m_pPlayer = pPlayer->AddComponent<PlatformerComponent>();
}

void Cellar::AddDoor(const std::function<void()>& onLeave)
{
	m_pDoor = m_pScene->Find("door")->AddComponent<InteractionComponent>();
	m_pDoor->Setup(m_pPlayer->GetOwner(), 38.f, [this] { return m_pTransition->IsBusy(); }, [this, onLeave] { m_pTransition->Leave(onLeave); });
}

void Cellar::Collect(const GameObject* pObject)
{
	if (const auto pBattery{ pObject->GetComponent<BatteryComponent>() })
		pBattery->Collect(m_pPlayer->GetOwner(), m_CollectedCount++);
}
