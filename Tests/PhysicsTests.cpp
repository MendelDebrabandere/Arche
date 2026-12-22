#include "Arche/Core/Timer.h"
#include "Arche/Physics/ColliderComponent.h"
#include "Arche/Physics/PhysicsComponent.h"
#include "Arche/Scene/Scene.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	constexpr float g_TimeStep{ 0.005f };

	GameObject* AddBox(Scene& scene, const glm::vec2& position, const glm::vec2& size)
	{
		GameObject* pBox{ scene.CreateGameObject() };
		pBox->GetTransform()->SetLocalPosition(position);
		pBox->AddComponent<ColliderComponent>()->SetSize(size);
		return pBox;
	}

	GameObject* AddWall(Scene& scene, const glm::vec2& position, const glm::vec2& size)
	{
		GameObject* pWall{ AddBox(scene, position, size) };
		pWall->AddComponent<PhysicsComponent>()->SetPhysicsSettings(false, true, true);
		return pWall;
	}

	void Simulate(Scene& scene, float seconds)
	{
		Time::GetInstance().SetFixedTimeStep(g_TimeStep);
		for (float time{}; time < seconds; time += g_TimeStep)
		{
			scene.FixedUpdate();
			scene.UpdateCleanup();
		}
	}
}

TEST("A falling object lands on the floor")
{
	Scene scene{ "test" };
	AddWall(scene, { 0.f, 100.f }, { 100.f, 10.f });
	GameObject* pBall{ AddBox(scene, { 50.f, 0.f }, { 10.f, 10.f }) };
	const auto pPhysics{ pBall->AddComponent<PhysicsComponent>() };

	Simulate(scene, 0.1f);
	CHECK(pBall->GetTransform()->GetWorldPosition().y > 0.f);
	CHECK(!pPhysics->GetCollisionState().BottomCollision);

	Simulate(scene, 2.f);
	CHECK(IsNear(pBall->GetTransform()->GetWorldPosition(), { 50.f, 90.f }, 0.1f));
	CHECK(pPhysics->GetCollisionState().BottomCollision);
}

TEST("A jump goes up and comes back down")
{
	Scene scene{ "test" };
	AddWall(scene, { 0.f, 100.f }, { 100.f, 10.f });
	GameObject* pBall{ AddBox(scene, { 50.f, 90.f }, { 10.f, 10.f }) };
	const auto pPhysics{ pBall->AddComponent<PhysicsComponent>() };

	pPhysics->Jump(-200.f);
	Simulate(scene, 0.2f);
	CHECK(pBall->GetTransform()->GetWorldPosition().y < 65.f);

	Simulate(scene, 2.f);
	CHECK(IsNear(pBall->GetTransform()->GetWorldPosition().y, 90.f, 0.1f));
}

TEST("A wall pushes back sideways")
{
	Scene scene{ "test" };
	AddWall(scene, { 50.f, 0.f }, { 10.f, 100.f });
	GameObject* pBox{ AddBox(scene, { 42.f, 40.f }, { 10.f, 10.f }) };
	const auto pPhysics{ pBox->AddComponent<PhysicsComponent>() };
	pPhysics->SetPhysicsSettings(false, true, false);

	Simulate(scene, g_TimeStep);
	CHECK(IsNear(pBox->GetTransform()->GetWorldPosition(), { 40.f, 40.f }));
	CHECK(pPhysics->GetCollisionState().RightCollision);
}

TEST("A platform only holds what falls on it from above")
{
	Scene scene{ "test" };
	AddWall(scene, { 0.f, 50.f }, { 100.f, 10.f })->GetComponent<PhysicsComponent>()->SetPlatform(true);
	GameObject* pBox{ AddBox(scene, { 40.f, 65.f }, { 10.f, 10.f }) };
	pBox->AddComponent<PhysicsComponent>()->Jump(-250.f);

	Simulate(scene, 2.f);
	CHECK(IsNear(pBox->GetTransform()->GetWorldPosition().y, 40.f, 0.1f));
}

TEST("An overlap function hears about every overlapping object")
{
	Scene scene{ "test" };
	GameObject* pCoin{ AddBox(scene, { 5.f, 5.f }, { 10.f, 10.f }) };
	AddBox(scene, { 50.f, 5.f }, { 10.f, 10.f });
	int count{};
	AddBox(scene, {}, { 10.f, 10.f })->GetComponent<ColliderComponent>()->SetOverlapFunction([&](const GameObject* pOther)
		{
			++count;
			CHECK(pOther == pCoin);
		});

	scene.FixedUpdate();
	CHECK(count == 1);
}

TEST("Two players can't pick up the same coin")
{
	Scene scene{ "test" };
	int coins{};
	for (int i{}; i < 2; ++i)
	{
		AddBox(scene, {}, { 10.f, 10.f })->GetComponent<ColliderComponent>()->SetOverlapFunction([&](GameObject* pOther)
			{
				if (pOther->HasComponent<PhysicsComponent>())
				{
					++coins;
					pOther->Destroy();
				}
			});
	}
	AddWall(scene, {}, { 10.f, 10.f });

	scene.FixedUpdate();
	CHECK(coins == 1);
}

TEST("A destroyed wall doesn't push anyone anymore")
{
	Scene scene{ "test" };
	GameObject* pWall{ AddWall(scene, { 5.f, 0.f }, { 50.f, 50.f }) };
	GameObject* pBox{ AddBox(scene, {}, { 10.f, 10.f }) };
	pBox->AddComponent<PhysicsComponent>()->SetPhysicsSettings(false, true, false);

	pWall->Destroy();
	scene.FixedUpdate();
	CHECK(IsNear(pBox->GetTransform()->GetWorldPosition(), {}));
}
