#include <initializer_list>

#include "Arche/Core/Timer.h"
#include "Arche/Movement/CrowdWalkerComponent.h"
#include "Arche/Movement/GlideComponent.h"
#include "Arche/Movement/HopComponent.h"
#include "Arche/Movement/SwingComponent.h"
#include "Arche/Movement/WalkComponent.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Scene/Scene.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	void Play(Scene& scene, float seconds)
	{
		constexpr float frameTime{ 0.01f };
		for (float time{}; time < seconds; time += frameTime)
		{
			Time::GetInstance().Advance(frameTime);
			scene.Update();
		}
	}

	// Four directions of two frames, each of 8 by 8 pixels
	WalkComponent* AddWalker(Scene& scene, const glm::vec2& position)
	{
		WriteImage("walker.png", { 16, 32 }, [](int, int) { return Color{ 255, 255, 255, 255 }; });

		GameObject* pWalker{ scene.CreateGameObject() };
		pWalker->GetTransform()->SetLocalPosition(position);
		pWalker->AddComponent<SpriteComponent>()->SetTexture("walker.png");
		const auto pWalk{ pWalker->AddComponent<WalkComponent>() };
		pWalk->SetAnimation(2, 0.1f);
		return pWalk;
	}

	void WalkFor(Scene& scene, WalkComponent* pWalk, const glm::vec2& direction, int frameCount)
	{
		for (int i{}; i < frameCount; ++i)
		{
			pWalk->Walk(direction);
			Play(scene, 0.01f);
		}
	}

	const glm::vec2& GetPosition(const Component* pComponent)
	{
		return pComponent->GetOwner()->GetTransform()->GetWorldPosition();
	}
}

TEST("A glide arrives on time")
{
	Scene scene{ "test" };
	const auto pGlide{ scene.CreateGameObject()->AddComponent<GlideComponent>() };
	pGlide->GlideTo({ 100.f, 40.f }, 1.f);

	Play(scene, 0.495f);
	CHECK(IsNear(GetPosition(pGlide), { 50.f, 20.f }, 0.1f));
	Play(scene, 0.6f);
	CHECK(IsNear(GetPosition(pGlide), { 100.f, 40.f }));
}

TEST("A glide that takes no time arrives right away")
{
	Scene scene{ "test" };
	const auto pGlide{ scene.CreateGameObject()->AddComponent<GlideComponent>() };
	pGlide->GlideTo({ 100.f, 40.f }, 0.f);
	Play(scene, 0.01f);
	CHECK(IsNear(GetPosition(pGlide), { 100.f, 40.f }));
}

TEST("Gliding can start and stop gently")
{
	Scene scene{ "test" };
	const auto pGlide{ scene.CreateGameObject()->AddComponent<GlideComponent>() };
	pGlide->GlideTo({ 100.f, 0.f }, 1.f, Ease::InOut);
	Play(scene, 0.2f);
	CHECK(GetPosition(pGlide).x < 15.f);
	Play(scene, 1.f);
	CHECK(IsNear(GetPosition(pGlide), { 100.f, 0.f }));
}

TEST("Something that swings goes there and comes back")
{
	Scene scene{ "test" };
	const auto pSwing{ scene.CreateGameObject()->AddComponent<SwingComponent>() };
	pSwing->Swing({ 10.f, 0.f }, { 110.f, 0.f }, 2.f);
	CHECK(IsNear(GetPosition(pSwing), { 10.f, 0.f }));

	Play(scene, 0.2f);
	CHECK(GetPosition(pSwing).x < 25.f); // Slow at first
	Play(scene, 0.8f);
	CHECK(IsNear(GetPosition(pSwing), { 110.f, 0.f }, 0.2f));
	Play(scene, 1.f);
	CHECK(IsNear(GetPosition(pSwing), { 10.f, 0.f }, 0.2f));
}

TEST("Someone who jumps comes back to the ground")
{
	Scene scene{ "test" };
	GameObject* pJumper{ AddWalker(scene, { 20.f, 20.f })->GetOwner() };
	const auto pSprite{ pJumper->GetComponent<SpriteComponent>() };
	pSprite->SetRenderOffset({ -4.f, -8.f });
	const auto pHop{ pJumper->AddComponent<HopComponent>() };

	pHop->Hop(6.f, 0.2f);
	Play(scene, 0.095f);
	CHECK(IsNear(pSprite->GetRenderOffset(), { -4.f, -14.f }));
	CHECK(IsNear(GetPosition(pHop), { 20.f, 20.f }));

	// Another jump in the air doesn't change where the ground is
	pHop->Hop(6.f, 0.2f);
	Play(scene, 0.3f);
	CHECK(IsNear(pSprite->GetRenderOffset(), { -4.f, -8.f }));
}

TEST("Someone who walks stays inside the bounds")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 50.f, 50.f }) };
	pWalk->SetBounds({ 0.f, 0.f, 60.f, 60.f });

	WalkFor(scene, pWalk, { 1.f, 0.f }, 10);
	CHECK(IsNear(GetPosition(pWalk), { 57.f, 50.f }, 0.1f));
	WalkFor(scene, pWalk, { 1.f, 0.f }, 10);
	CHECK(IsNear(GetPosition(pWalk), { 60.f, 50.f }));
}

TEST("Someone without bounds can walk anywhere")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 50.f, 50.f }) };
	WalkFor(scene, pWalk, { 1.f, 0.f }, 10);
	CHECK(IsNear(GetPosition(pWalk), { 57.f, 50.f }, 0.1f));
}

TEST("Someone who walks into an obstacle slides along it")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 50.f, 50.f }) };
	pWalk->SetBounds({ 0.f, 0.f, 200.f, 200.f });
	pWalk->SetObstacles({ { 60.f, 0.f, 20.f, 200.f } });

	WalkFor(scene, pWalk, { 1.f, 1.f }, 100);
	CHECK(GetPosition(pWalk).x < 60.f);
	CHECK(GetPosition(pWalk).y > 80.f);
}

TEST("Someone walks to a position and stops exactly there")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 10.f, 10.f }) };
	pWalk->WalkTo({ 40.f, 20.f });
	Play(scene, 0.1f);
	CHECK(!pWalk->HasArrived());
	Play(scene, 1.f);
	CHECK(pWalk->HasArrived());
	CHECK(GetPosition(pWalk) == glm::vec2(40.f, 20.f));
}

TEST("The sprite shows which way someone walks")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 50.f, 50.f }) };
	pWalk->SetBounds({ 0.f, 0.f, 200.f, 200.f });
	const auto pSprite{ pWalk->GetOwner()->GetComponent<SpriteComponent>() };

	for (const auto& [direction, row] : { std::pair{ glm::vec2{ 0.f, 1.f }, 0 }, { glm::vec2{ 1.f, 0.f }, 1 },
										{ glm::vec2{ -1.f, 0.f }, 2 }, { glm::vec2{ 0.f, -1.f }, 3 } })
	{
		WalkFor(scene, pWalk, direction, 2);
		CHECK(pSprite->GetFrame().y == row * 8);
	}

	Play(scene, 0.3f);
	CHECK(pSprite->GetFrame().x == 0);
}

TEST("Someone who walks diagonally looks the way that was pressed last")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 50.f, 50.f }) };

	WalkFor(scene, pWalk, { 1.f, 0.f }, 5);
	WalkFor(scene, pWalk, { 1.f, 1.f }, 5);
	CHECK(pWalk->GetDirection() == WalkDirection::Down);

	WalkFor(scene, pWalk, { 0.f, 1.f }, 5);
	WalkFor(scene, pWalk, { -1.f, 1.f }, 5);
	CHECK(pWalk->GetDirection() == WalkDirection::Left);

	// A stick is never exactly diagonal
	WalkFor(scene, pWalk, { -0.6f, -0.7f }, 5);
	CHECK(pWalk->GetDirection() == WalkDirection::Up);
}

TEST("A walk begins with a step, and not with standing still")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 50.f, 50.f }) };
	const auto pSprite{ pWalk->GetOwner()->GetComponent<SpriteComponent>() };
	constexpr int frameWidth{ 8 };

	WalkFor(scene, pWalk, { 1.f, 0.f }, 1);
	CHECK(pSprite->GetFrame().x == frameWidth);
	WalkFor(scene, pWalk, { 1.f, 0.f }, 12);
	CHECK(pSprite->GetFrame().x == 0);

	WalkFor(scene, pWalk, { 1.f, 0.f }, 10);
	Play(scene, 0.01f);
	CHECK(pSprite->GetFrame().x == 0);
}

TEST("A crowd walks around whoever is in the way, and starts again at the other side")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 0.f, 50.f }) };
	pWalk->SetBounds({ -20.f, 0.f, 240.f, 200.f });
	GameObject* pStone{ scene.CreateGameObject() };
	pStone->GetTransform()->SetLocalPosition(80.f, 51.f);

	const auto pCrowdWalker{ pWalk->GetOwner()->AddComponent<CrowdWalkerComponent>() };
	pCrowdWalker->Setup(0.f, 200.f, 1.f);
	pCrowdWalker->AddToAvoid(pStone);

	float closest{ 1000.f };
	bool hasStartedAgain{};
	float lastX{};
	for (int i{}; i < 350; ++i)
	{
		Play(scene, 0.01f);
		closest = std::min(closest, glm::distance(GetPosition(pWalk), pStone->GetTransform()->GetWorldPosition()));
		hasStartedAgain = hasStartedAgain || GetPosition(pWalk).x < lastX - 100.f;
		lastX = GetPosition(pWalk).x;
	}
	CHECK(closest > 10.f);
	CHECK(hasStartedAgain);

	CHECK_THROWS(scene.CreateGameObject()->AddComponent<CrowdWalkerComponent>(), "needs a WalkComponent");
}

TEST("A crowd forgets whoever is destroyed")
{
	Scene scene{ "test" };
	const auto pWalk{ AddWalker(scene, { 60.f, 50.f }) };
	GameObject* pStone{ scene.CreateGameObject() };
	pStone->GetTransform()->SetLocalPosition(80.f, 51.f);

	const auto pCrowdWalker{ pWalk->GetOwner()->AddComponent<CrowdWalkerComponent>() };
	pCrowdWalker->Setup(0.f, 200.f, 1.f);
	pCrowdWalker->AddToAvoid(pStone);
	Play(scene, 0.1f);
	CHECK(GetPosition(pWalk).y < 50.f);

	pStone->Destroy();
	Play(scene, 0.5f);
	scene.UpdateCleanup();
	Play(scene, 0.5f);
	CHECK(IsNear(GetPosition(pWalk).y, 50.f, 1.f));
}

TEST("Someone in a crowd goes around in one smooth curve, on the side where there is room")
{
	Scene scene{ "test" };
	GameObject* pStone{ scene.CreateGameObject() };
	for (const float stoneY : { 9.f, 40.f, 50.f, 60.f, 91.f })
	{
		pStone->GetTransform()->SetLocalPosition(80.f, stoneY);
		const float lane{ stoneY < 50.f ? stoneY - 1.f : stoneY + 1.f };
		const auto pWalk{ AddWalker(scene, { 0.f, lane }) };
		pWalk->SetBounds({ 0.f, 0.f, 400.f, 100.f });
		const auto pCrowdWalker{ pWalk->GetOwner()->AddComponent<CrowdWalkerComponent>() };
		pCrowdWalker->Setup(0.f, 400.f, 1.f);
		pCrowdWalker->AddToAvoid(pStone);

		// Away from their lane, and back again
		int turnCount{};
		float lastStep{};
		float lastY{ lane };
		for (int i{}; i < 300; ++i)
		{
			Play(scene, 0.01f);
			const float step{ GetPosition(pWalk).y - lastY };
			if (step * lastStep < 0.f)
				++turnCount;
			if (step != 0.f)
				lastStep = step;
			lastY = GetPosition(pWalk).y;
			CHECK(glm::distance(GetPosition(pWalk), glm::vec2{ 80.f, stoneY }) > 10.f);
		}
		CHECK(turnCount == 1);
		CHECK(std::abs(lastY - lane) < 1.f);
	}
}

TEST("Areas next to each other share no points")
{
	constexpr FloatRect left{ 0.f, 0.f, 10.f, 10.f };
	constexpr FloatRect right{ 10.f, 0.f, 10.f, 10.f };
	CHECK(left.Contains({ 0.f, 0.f }) && left.Contains({ 9.9f, 9.9f }));
	CHECK(!left.Contains({ 10.f, 5.f }) && right.Contains({ 10.f, 5.f }));
	CHECK(!left.Overlaps(right));
	CHECK(left.Overlaps({ 9.f, 9.f, 10.f, 10.f }));
	CHECK(!left.Overlaps({ 5.f, 5.f, 0.f, 0.f }));
}
