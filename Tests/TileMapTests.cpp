#include <sstream>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/Timer.h"
#include "Arche/Physics/ColliderComponent.h"
#include "Arche/Physics/PhysicsComponent.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/TileMapComponent.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Scene/SceneFile.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	constexpr Color g_Red{ 255, 0, 0, 255 };
	constexpr Color g_Green{ 0, 255, 0, 255 };

	// Tiles of 10 by 10: the first one is red, and the second one is green
	TileMapComponent* AddMap(Scene& scene, const std::string& tiles)
	{
		WriteImage("tiles.png", { 20, 10 }, [](int x, int) { return x < 10 ? g_Red : g_Green; });
		WriteText("map.csv", tiles);

		const auto pMap{ scene.CreateGameObject()->AddComponent<TileMapComponent>() };
		pMap->SetTexture("tiles.png");
		pMap->SetTileSize({ 10, 10 });
		pMap->LoadTiles("map.csv");
		return pMap;
	}

	GameObject* AddBall(Scene& scene, const glm::vec2& position)
	{
		GameObject* pBall{ scene.CreateGameObject() };
		pBall->GetTransform()->SetLocalPosition(position);
		pBall->AddComponent<ColliderComponent>()->SetSize({ 6.f, 6.f });
		pBall->AddComponent<PhysicsComponent>();
		return pBall;
	}

	void Simulate(Scene& scene, float seconds)
	{
		constexpr float timeStep{ 0.005f };
		Time::GetInstance().SetFixedTimeStep(timeStep);
		for (float time{}; time < seconds; time += timeStep)
		{
			scene.FixedUpdate();
			scene.UpdateCleanup();
		}
	}
}

TEST("A tile map draws each tile from the picture")
{
	Scene scene{ "test" };
	TileMapComponent* pMap{ AddMap(scene, "-1,0\r\n1,-1\r\n") };
	pMap->GetOwner()->GetTransform()->SetLocalPosition(5.f, 5.f);
	CHECK(pMap->GetSize() == glm::ivec2(2, 2));
	CHECK(pMap->GetTile({ 0, 1 }) == 1);
	CHECK(pMap->GetTile({ 2, 0 }) == TileMapComponent::Empty);
	CHECK(pMap->GetCell({ 16.f, 4.f }) == glm::ivec2(1, -1));

	auto& renderer{ Renderer::GetInstance() };
	renderer.SetBackgroundColor({ 0, 0, 0, 255 });
	renderer.Clear();
	scene.Render();
	CHECK(IsColor(GetPixel(6, 6), { 0, 0, 0, 255 }));
	CHECK(IsColor(GetPixel(16, 6), g_Red));
	CHECK(IsColor(GetPixel(6, 16), g_Green));

	// Only a part of the map is on the screen now
	scene.GetCamera().SetPosition({ 10.f, 5.f });
	renderer.Clear();
	scene.Render();
	CHECK(IsColor(GetPixel(5, 0), g_Red));
	CHECK(IsColor(GetPixel(0, 10), g_Green));
}

TEST("Solid tiles next to each other are one collider")
{
	Scene scene{ "test" };
	TileMapComponent* pMap{ AddMap(scene, "0,-1,-1,0\n0,0,0,0\n0,0,0,0\n-1,1,1,-1\n-1,1,1,-1\n") };
	pMap->SetSolidTiles({ 0 });
	pMap->SetPlatformTiles({ 1 });
	Simulate(scene, 0.01f);

	// Two pillars that go on inside the floor, the rest of the floor, and two rows of platforms
	CHECK(pMap->GetOwner()->GetChildren().size() == 5);

	pMap->SetSolidTiles({});
	Simulate(scene, 0.01f);
	CHECK(pMap->GetOwner()->GetChildren().size() == 2);
}

TEST("A falling object lands on solid tiles, and jumps through a platform from below")
{
	Scene scene{ "test" };
	TileMapComponent* pMap{ AddMap(scene, "-1,-1\n-1,-1\n-1,-1\n-1,1\n-1,-1\n-1,-1\n0,0\n") };
	pMap->SetSolidTiles({ 0 });
	pMap->SetPlatformTiles({ 1 });
	const GameObject* pLeft{ AddBall(scene, { 2.f, 0.f }) };
	const GameObject* pRight{ AddBall(scene, { 12.f, 0.f }) };
	const GameObject* pJumper{ AddBall(scene, { 12.f, 50.f }) };
	pJumper->GetComponent<PhysicsComponent>()->Jump(-250.f);
	pRight->GetComponent<ColliderComponent>()->SetLayers(2, 1);
	pJumper->GetComponent<ColliderComponent>()->SetLayers(4, 1);

	Simulate(scene, 3.f);
	CHECK(IsNear(pLeft->GetTransform()->GetWorldPosition().y, 54.f, 0.1f));
	CHECK(IsNear(pRight->GetTransform()->GetWorldPosition().y, 24.f, 0.1f));
	CHECK(IsNear(pJumper->GetTransform()->GetWorldPosition().y, 24.f, 0.1f));
}

TEST("A tile map is saved without its colliders")
{
	Scene scene{ "test" };
	AddMap(scene, "0,1\n")->SetSolidTiles({ 0, 1 });
	Simulate(scene, 0.01f);
	const std::string path{ ResourceManager::GetInstance().GetFullPath("map.scene") };
	SaveScene(scene, path);

	Scene loaded{ "loaded" };
	LoadScene(loaded, path);
	CHECK(loaded.GetAllObjects().front()->GetChildren().empty());
	Simulate(loaded, 0.01f);
	CHECK(loaded.GetAllObjects().front()->GetChildren().size() == 1);
}

TEST("A mistake in the tiles says where it is")
{
	Scene scene{ "test" };
	CHECK_THROWS(AddMap(scene, "0,1\n0\n"), "map.csv line 2");
	CHECK_THROWS(AddMap(scene, "0,x\n"), "map.csv line 1");
	CHECK_THROWS(scene.CreateGameObject()->AddComponent<TileMapComponent>()->LoadTiles("missing.csv"), "missing.csv");
}
