#include <vector>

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

TEST("Colliders are found wherever they are, also when they move or cover many cells")
{
	Scene scene{ "test" };
	int count{};
	GameObject* pPlayer{ AddBox(scene, {}, { 10.f, 10.f }) };
	pPlayer->GetComponent<ColliderComponent>()->SetOverlapFunction([&](const GameObject*) { ++count; });
	AddBox(scene, { -300.f, -300.f }, { 200.f, 200.f });
	AddBox(scene, { 64.f, 0.f }, { 10.f, 10.f });
	AddBox(scene, { 5000.f, -100000.f }, { 50.f, 200000.f });

	const auto countAt = [&](const glm::vec2& position)
		{
			count = 0;
			pPlayer->GetTransform()->SetLocalPosition(position);
			scene.FixedUpdate();
			return count;
		};
	CHECK(countAt({ 0.f, 0.f }) == 0);
	CHECK(countAt({ -200.f, -150.f }) == 1);
	CHECK(countAt({ -310.f, -310.f }) == 1);
	CHECK(countAt({ -311.f, -311.f }) == 0);
	CHECK(countAt({ 54.f, 0.f }) == 1); // Only just touching, at the edge of a cell
	CHECK(countAt({ 5010.f, 90000.f }) == 1);

	pPlayer->GetComponent<ColliderComponent>()->SetSize({ 10000.f, 10000.f });
	CHECK(countAt({ -1000.f, -1000.f }) == 3);
}

TEST("The grid finds the same collisions as checking everything")
{
	Scene scene{ "test" };
	std::vector<ColliderComponent*> pColliders{};
	std::vector<std::vector<const GameObject*>> found(60);
	for (int i{}; i < 60; ++i)
	{
		const glm::vec2 position{ i * 73 % 400 - 200, i * 131 % 400 - 200 };
		const glm::vec2 size{ 5 + i * 17 % 90, 5 + i * 29 % 90 };
		pColliders.push_back(AddBox(scene, position, size)->GetComponent<ColliderComponent>());
		pColliders.back()->SetOverlapFunction([&found, i](const GameObject* pOther) { found[i].push_back(pOther); });
	}
	scene.FixedUpdate();

	size_t total{};
	for (size_t i{}; i < pColliders.size(); ++i)
	{
		std::vector<const GameObject*> expected{};
		for (const ColliderComponent* pOther : pColliders)
		{
			if (pOther != pColliders[i] && pColliders[i]->GetOverlap(pOther))
				expected.push_back(pOther->GetOwner());
		}
		CHECK(found[i] == expected);
		total += expected.size();
	}
	CHECK(total > 60);
}

TEST("The colliders of children count, but not for their own family")
{
	Scene scene{ "test" };
	GameObject* pCrate{ scene.CreateGameObject() };
	pCrate->AddComponent<PhysicsComponent>()->SetPhysicsSettings(false, true, true);
	for (const float x : { 0.f, 30.f })
	{
		GameObject* pPlank{ pCrate->CreateGameObject() };
		pPlank->GetTransform()->SetLocalPosition(x, 100.f);
		const auto pCollider{ pPlank->AddComponent<ColliderComponent>() };
		pCollider->SetSize({ 40.f, 10.f });
		pCollider->SetOverlapFunction([&](const GameObject* pOther) { CHECK(pOther->GetParent() != pCrate); });
	}

	GameObject* pBall{ AddBox(scene, { 50.f, 50.f }, { 10.f, 10.f }) };
	pBall->AddComponent<PhysicsComponent>();
	Simulate(scene, 2.f);
	CHECK(IsNear(pBall->GetTransform()->GetWorldPosition(), { 50.f, 90.f }, 0.1f));
}

TEST("Two colliders only touch when both of their layers agree")
{
	Scene scene{ "test" };
	constexpr std::uint32_t player{ 1 };
	constexpr std::uint32_t ghost{ 2 };
	int count{};
	const auto pPlayer{ AddBox(scene, {}, { 10.f, 10.f })->GetComponent<ColliderComponent>() };
	const auto pGhost{ AddBox(scene, {}, { 10.f, 10.f })->GetComponent<ColliderComponent>() };
	pPlayer->SetOverlapFunction([&](const GameObject*) { ++count; });

	pGhost->SetLayers(ghost, ghost);
	scene.FixedUpdate();
	CHECK(count == 0);
	pGhost->SetLayers(ghost, player | ghost);
	scene.FixedUpdate();
	CHECK(count == 1);
	pPlayer->SetLayers(player, player);
	scene.FixedUpdate();
	CHECK(count == 1);
}

TEST("An overlap function can remove the colliders that are next")
{
	Scene scene{ "test" };
	std::vector<GameObject*> pCoins{};
	int count{};
	AddBox(scene, {}, { 10.f, 10.f })->GetComponent<ColliderComponent>()->SetOverlapFunction([&](const GameObject*)
		{
			++count;
			for (GameObject* pCoin : pCoins)
				pCoin->RemoveComponent<ColliderComponent>();
		});
	for (int i{}; i < 3; ++i)
		pCoins.push_back(AddBox(scene, {}, { 10.f, 10.f }));

	scene.FixedUpdate();
	scene.FixedUpdate();
	CHECK(count == 1);
}
