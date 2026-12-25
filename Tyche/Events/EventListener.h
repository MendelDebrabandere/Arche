#pragma once
#include "Tyche/Events/Event.h"

namespace tyche
{
	class EventListener
	{
	public:
		EventListener() = default;
		virtual ~EventListener() = default;
		EventListener(const EventListener&) = delete;
		EventListener(EventListener&&) = delete;
		EventListener& operator=(const EventListener&) = delete;
		EventListener& operator=(EventListener&&) = delete;

		virtual void OnEvent(const Event& event) = 0;
	};
}
