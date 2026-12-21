#include "EventQueue.h"

#include <algorithm>

using namespace arche;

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

void EventQueue::RemoveListener(int listenerId)
{
	std::vector<EventListener*> newListeners;

	for (auto* listener : m_Listeners)
	{
		if (listener && listener->GetId() != listenerId)
		{
			newListeners.push_back(listener);
		}
	}

	m_Listeners = newListeners;
}