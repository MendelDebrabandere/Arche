#include <functional>
#include <string>

#include "Arche/Scene/CameraComponent.h"
#include "Arche/Scene/GameObjectHandle.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Scene/SceneManager.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	// Does whatever the test wants during an update
	class ScriptComponent final : public Component
	{
	public:
		std::function<void()> OnUpdate{};
		std::function<void()> OnFixedUpdate{};
		std::function<void()> OnRender{};

		void Update() override { if (OnUpdate) OnUpdate(); }
		void FixedUpdate() override { if (OnFixedUpdate) OnFixedUpdate(); }
		void Render() const override { if (OnRender) OnRender(); }
	};

	class OtherComponent final : public Component {};
}

TEST("Children move along with their parent")
{
	Scene scene{ "test" };
	GameObject* pParent{ scene.CreateGameObject() };
	GameObject* pChild{ pParent->CreateGameObject() };
	GameObject* pGrandchild{ pChild->CreateGameObject() };

	pParent->GetTransform()->SetLocalPosition(100.f, 50.f);
	pChild->GetTransform()->SetLocalPosition(10.f, 0.f);
	pGrandchild->GetTransform()->SetLocalPosition(1.f, 2.f);
	CHECK(IsNear(pGrandchild->GetTransform()->GetWorldPosition(), { 111.f, 52.f }));

	pParent->GetTransform()->Translate(-100.f, 0.f);
	CHECK(IsNear(pGrandchild->GetTransform()->GetWorldPosition(), { 11.f, 52.f }));

	pGrandchild->GetTransform()->SetWorldPosition(0.f, 0.f);
	CHECK(IsNear(pGrandchild->GetTransform()->GetLocalPosition(), { -10.f, -50.f }));
}

TEST("An object stays in place when it gets another parent")
{
	Scene scene{ "test" };
	GameObject* pParent{ scene.CreateGameObject() };
	GameObject* pObject{ scene.CreateGameObject() };
	pParent->GetTransform()->SetLocalPosition(30.f, 30.f);
	pObject->GetTransform()->SetLocalPosition(5.f, 5.f);

	pObject->SetParent(pParent);
	CHECK(pObject->GetParent() == pParent);
	CHECK(scene.GetAllObjects().size() == 1);
	CHECK(IsNear(pObject->GetTransform()->GetWorldPosition(), { 5.f, 5.f }));

	pObject->SetParent(nullptr);
	CHECK(!pObject->GetParent());
	CHECK(scene.GetAllObjects().size() == 2);
	CHECK(IsNear(pObject->GetTransform()->GetWorldPosition(), { 5.f, 5.f }));
}

TEST("An object can't become its own ancestor")
{
	Scene scene{ "test" };
	GameObject* pParent{ scene.CreateGameObject() };
	GameObject* pChild{ pParent->CreateGameObject() };

	pParent->SetParent(pChild);
	pParent->SetParent(pParent);
	CHECK(!pParent->GetParent());
	CHECK(pChild->GetParent() == pParent);
}

TEST("Objects made during an update join the scene after it")
{
	Scene scene{ "test" };
	int updateCount{};
	const auto pScript{ scene.CreateGameObject()->AddComponent<ScriptComponent>() };
	pScript->OnUpdate = [&]
		{
			// Enough of them to make the list of objects grow while it is being used
			for (int i{}; i < 50; ++i)
				scene.CreateGameObject()->AddComponent<ScriptComponent>()->OnUpdate = [&] { ++updateCount; };
			pScript->OnUpdate = nullptr;
		};

	scene.Update();
	CHECK(updateCount == 0);
	CHECK(scene.GetAllObjects().size() == 51);

	scene.Update();
	CHECK(updateCount == 50);
}

TEST("A parent set during an update waits for the end of it")
{
	Scene scene{ "test" };
	GameObject* pFirst{ scene.CreateGameObject() };
	GameObject* pSecond{ scene.CreateGameObject() };
	pFirst->AddComponent<ScriptComponent>()->OnUpdate = [&]
		{
			pFirst->SetParent(pSecond);
			CHECK(!pFirst->GetParent());
		};

	scene.Update();
	CHECK(pFirst->GetParent() == pSecond);
}

TEST("A destroyed object stops right away and is removed later, with its children")
{
	Scene scene{ "test" };
	int updateCount{};
	GameObject* pDestroyer{ scene.CreateGameObject() };
	GameObject* pVictim{ scene.CreateGameObject() };
	pVictim->CreateGameObject()->AddComponent<ScriptComponent>()->OnUpdate = [&] { ++updateCount; };
	pDestroyer->AddComponent<ScriptComponent>()->OnUpdate = [&] { pVictim->Destroy(); };

	scene.Update();
	CHECK(updateCount == 0);
	CHECK(scene.GetAllObjects().size() == 2);

	scene.UpdateCleanup();
	CHECK(scene.GetAllObjects().size() == 1);
}

TEST("An object that isn't visible still updates, but isn't drawn")
{
	Scene scene{ "test" };
	int updateCount{};
	int renderCount{};
	GameObject* pParent{ scene.CreateGameObject() };
	const auto pScript{ pParent->CreateGameObject()->AddComponent<ScriptComponent>() };
	pScript->OnUpdate = [&] { ++updateCount; };
	pScript->OnRender = [&] { ++renderCount; };

	pParent->SetVisible(false);
	scene.Update();
	scene.Render();
	CHECK(updateCount == 1 && renderCount == 0);

	pParent->SetVisible(true);
	scene.Render();
	CHECK(renderCount == 1);
}

TEST("Removing everything during an update is safe")
{
	Scene scene{ "test" };
	scene.CreateGameObject()->AddComponent<ScriptComponent>()->OnUpdate = [&]
		{
			scene.CreateGameObject();
			scene.RemoveAll();
		};
	scene.CreateGameObject();

	scene.Update();
	scene.UpdateCleanup();
	CHECK(scene.GetAllObjects().empty());
}

TEST("An object has one component of each kind")
{
	Scene scene{ "test" };
	GameObject* pObject{ scene.CreateGameObject() };

	CHECK(!pObject->HasComponent<OtherComponent>());
	const auto pComponent{ pObject->AddComponent<OtherComponent>() };
	CHECK(pComponent->GetOwner() == pObject);
	CHECK(pObject->GetComponent<OtherComponent>() == pComponent);
	CHECK(pObject->GetOrAddComponent<OtherComponent>() == pComponent);
	CHECK_THROWS(pObject->AddComponent<OtherComponent>(), "already has");

	CHECK(pObject->RemoveComponent<OtherComponent>());
	CHECK(!pObject->RemoveComponent<OtherComponent>());
	CHECK(!pObject->HasComponent<OtherComponent>());
}

TEST("The camera follows its object and stays inside the world")
{
	Scene scene{ "test" };
	GameObject* pObject{ scene.CreateGameObject() };
	pObject->AddComponent<CameraComponent>()->SetWorldSize({ 400.f, 90.f });

	// The screen of the tests is 160 by 90
	pObject->GetTransform()->SetLocalPosition(200.f, 45.f);
	scene.Update();
	CHECK(IsNear(scene.GetCamera().GetPosition(), { 120.f, 0.f }));

	pObject->GetTransform()->SetLocalPosition(390.f, 80.f);
	scene.Update();
	CHECK(IsNear(scene.GetCamera().GetPosition(), { 240.f, 0.f }));
}

TEST("Only the active scene updates")
{
	auto& manager{ SceneManager::GetInstance() };
	int firstCount{};
	int secondCount{};
	manager.CreateScene("first")->CreateGameObject()->AddComponent<ScriptComponent>()->OnUpdate = [&] { ++firstCount; };
	manager.CreateScene("second")->CreateGameObject()->AddComponent<ScriptComponent>()->OnUpdate = [&] { ++secondCount; };

	manager.Update();
	CHECK(firstCount == 0 && secondCount == 0);

	manager.SetActiveScene("second");
	manager.Update();
	CHECK(firstCount == 0 && secondCount == 1);

	CHECK_THROWS(manager.SetActiveScene("third"), "third");
	CHECK(manager.GetActiveScene()->GetName() == "second");
}

TEST("A handle knows when its object is gone")
{
	GameObjectHandle fromScene{};
	CHECK(!fromScene.Get());
	CHECK(!GameObjectHandle{ nullptr }.Get());
	{
		Scene scene{ "test" };
		GameObject* pParent{ scene.CreateGameObject() };
		GameObject* pChild{ pParent->CreateGameObject() };
		const GameObjectHandle parent{ pParent };
		const GameObjectHandle child{ pChild };
		CHECK(parent.Get() == pParent && child.Get() == pChild);

		// Right away, just like it stops updating, and also for its children
		pParent->Destroy();
		CHECK(!parent.Get() && !child.Get());
		CHECK(!GameObjectHandle{ pParent }.Get());
		scene.UpdateCleanup();
		CHECK(!parent.Get() && !child.Get());

		fromScene = scene.CreateGameObject();
		CHECK(fromScene.Get());
	}
	// Nobody destroyed this one, but its scene is gone
	CHECK(!fromScene.Get());
}

TEST("A scene can remove itself while it updates")
{
	auto& manager{ SceneManager::GetInstance() };
	Scene* pOld{ manager.CreateScene("old") };
	Scene* pNew{ manager.CreateScene("new") };
	const GameObjectHandle oldObject{ pOld->CreateGameObject() };
	const GameObjectHandle newObject{ pNew->CreateGameObject() };

	bool hasFinished{};
	oldObject.Get()->AddComponent<ScriptComponent>()->OnUpdate = [&]
		{
			manager.RemoveScene(pOld);
			manager.RemoveScene(pOld);
			manager.SetActiveScene(pNew);
			hasFinished = oldObject.Get() != nullptr;
		};
	manager.SetActiveScene(pOld);
	manager.Update();
	CHECK(hasFinished);

	manager.UpdateCleanup();
	CHECK(!oldObject.Get());
	CHECK(newObject.Get());
	CHECK(manager.GetActiveScene() == pNew);
	CHECK_THROWS(manager.SetActiveScene("old"), "old");
}

TEST("Without its active scene, the game goes on with nothing")
{
	auto& manager{ SceneManager::GetInstance() };
	Scene* pScene{ manager.CreateScene("only") };
	manager.SetActiveScene(pScene);
	manager.RemoveScene(pScene);
	manager.UpdateCleanup();
	CHECK(!manager.GetActiveScene());

	manager.FixedUpdate();
	manager.Update();
	manager.UpdateCleanup();
	manager.Render();
}
