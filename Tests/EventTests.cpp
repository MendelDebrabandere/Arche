#include <functional>
#include <string>
#include <vector>

#include "Arche/Events/EventQueue.h"
#include "Arche/Events/Subject.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	class Listener final : public EventListener
	{
	public:
		Listener() { EventQueue::GetInstance().AddListener(this); }
		~Listener() override { EventQueue::GetInstance().RemoveListener(this); }

		std::vector<std::string> Heard{};
		std::function<void()> OnHear{};

		void OnEvent(const Event& event) override
		{
			Heard.push_back(event.name);
			if (OnHear) OnHear();
		}
	};

	class NumberObserver final : public Observer<int>
	{
	public:
		int Sum{};
		bool IsSubjectGone{};
		std::function<void()> OnNumber{};

		void HandleEvent(int number) override
		{
			Sum += number;
			if (OnNumber) OnNumber();
		}
		void OnSubjectDestroy() override { IsSubjectGone = true; }
	};
}

TEST("Events wait in the queue, and arrive in order")
{
	auto& events{ EventQueue::GetInstance() };
	Listener listener{};
	events.SendEvent({ "first" });
	events.SendEvent({ "second" });
	CHECK(listener.Heard.empty());

	events.NotifyListeners();
	CHECK((listener.Heard == std::vector<std::string>{ "first", "second" }));

	events.NotifyListeners();
	CHECK(listener.Heard.size() == 2);
}

TEST("Listeners can come and go while an event is handled")
{
	auto& events{ EventQueue::GetInstance() };
	Listener first{};
	Listener second{};
	first.OnHear = [&] { events.RemoveListener(&second); };
	events.SendEvent({ "event" });
	events.NotifyListeners();
	CHECK(first.Heard.size() == 1);
	CHECK(second.Heard.empty());
}

TEST("A subject tells all of its observers, until it is gone")
{
	NumberObserver first{};
	NumberObserver second{};
	{
		Subject<int> subject{};
		subject.AddObserver(&first);
		subject.AddObserver(&second);
		subject.Notify(2);

		subject.RemoveObserver(&second);
		subject.Notify(3);
	}
	CHECK(first.Sum == 5 && first.IsSubjectGone);
	CHECK(second.Sum == 2 && !second.IsSubjectGone);
}

TEST("An observer can stop observing while it is being told")
{
	NumberObserver first{};
	NumberObserver second{};
	NumberObserver third{};
	Subject<int> subject{};
	subject.AddObserver(&first);
	subject.AddObserver(&second);
	subject.AddObserver(&third);
	first.OnNumber = [&]
		{
			subject.RemoveObserver(&first);
			subject.RemoveObserver(&third);
		};

	subject.Notify(1);
	CHECK(first.Sum == 1);
	CHECK(second.Sum == 1);
	CHECK(third.Sum == 0);
}
