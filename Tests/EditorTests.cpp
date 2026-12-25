#include <memory>

#include "Arche/Core/Timer.h"
#include "Arche/Events/EventQueue.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Scene/SceneManager.h"
#include "Editor/PlayMode.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	class TestGame final : public Game
	{
	public:
		TestGame()
		{
			++s_Count;
			Scene* pScene{ SceneManager::GetInstance().CreateScene("place") };
			pScene->CreateGameObject()->SetName("robot");
			SceneManager::GetInstance().SetActiveScene(pScene);
		}
		~TestGame() override { --s_Count; }

		static inline int s_Count{};
	};

	GameObject* GetRobot()
	{
		return SceneManager::GetInstance().GetActiveScene()->Find("robot");
	}

	float GetTimeOfOneFrame()
	{
		Time::GetInstance().Advance(0.01f);
		return Time::GetInstance().GetDelta();
	}

	class EventCounter final : public EventListener
	{
	public:
		EventCounter() { EventQueue::GetInstance().AddListener(this); }
		~EventCounter() override { EventQueue::GetInstance().RemoveListener(this); }

		void OnEvent(const Event&) override { ++Count; }

		int Count{};
	};
}

TEST("Time only goes by between Play and Stop")
{
	PlayMode playMode{ [] { return std::make_unique<TestGame>(); } };
	CHECK(!playMode.IsPlaying() && GetTimeOfOneFrame() == 0.f);

	playMode.Play();
	CHECK(playMode.IsPlaying() && GetTimeOfOneFrame() > 0.f);

	playMode.Stop();
	CHECK(!playMode.IsPlaying() && GetTimeOfOneFrame() == 0.f);
}

TEST("Stop puts everything back as it was before Play")
{
	PlayMode playMode{ [] { return std::make_unique<TestGame>(); } };
	playMode.Play();
	GetRobot()->GetTransform()->SetLocalPosition({ 50.f, 0.f });
	EventQueue::GetInstance().SendEvent({ "still waiting" });

	playMode.Stop();
	CHECK(TestGame::s_Count == 1);
	CHECK(IsNear(GetRobot()->GetTransform()->GetLocalPosition(), { 0.f, 0.f }));

	EventCounter counter{};
	EventQueue::GetInstance().NotifyListeners();
	CHECK(counter.Count == 0);
}

TEST("The game is gone when the editor closes")
{
	{
		const PlayMode playMode{ [] { return std::make_unique<TestGame>(); } };
		CHECK(TestGame::s_Count == 1);
	}
	CHECK(TestGame::s_Count == 0);
	CHECK(!SceneManager::GetInstance().GetActiveScene());
}
