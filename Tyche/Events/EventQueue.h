#pragma once

#include "Tyche/Core/Singleton.h"

#include "Tyche/Events/Event.h"
#include "Tyche/Events/EventListener.h"

#include <queue>
#include <vector>

namespace tyche
{
	class EventQueue final : public Singleton<EventQueue>
	{
	public:

		//add event to queue
		void SendEvent(const Event& event);

		//once every frame do all the events
		void NotifyListeners();

		//the events that are still waiting never happen
		void Clear();

		void AddListener(EventListener* listener);
		void RemoveListener(EventListener* listener);

	private:
		bool PollEvent(Event& e);

		std::queue<Event> m_EventQueue{};
		std::vector<EventListener*> m_Listeners;
	};
}

