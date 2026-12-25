#include "Tyche/Events/EventQueue.h"

#include <algorithm>

using namespace tyche;

void EventQueue::SendEvent(const Event& event)
{
	m_EventQueue.push(event);
}

void EventQueue::NotifyListeners()
{
	Event e{};
	while (PollEvent(e))
	{
		// Loop over a copy, since a listener can add or remove listeners while handling the event
		const auto listeners{ m_Listeners };
		for (auto listener : listeners)
		{
			if (std::ranges::find(m_Listeners, listener) != m_Listeners.end())
				listener->OnEvent(e);
		}
	}
}

void EventQueue::Clear()
{
	m_EventQueue = {};
}

bool EventQueue::PollEvent(Event& e)
{
	if (m_EventQueue.empty())
		return false;

	e = m_EventQueue.front();
	m_EventQueue.pop();

	return true;
}

void EventQueue::AddListener(EventListener* listener)
{
	m_Listeners.push_back(listener);
}

void EventQueue::RemoveListener(EventListener* listener)
{
	std::erase(m_Listeners, listener);
}
