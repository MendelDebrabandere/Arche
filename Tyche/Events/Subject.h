#pragma once
#include <algorithm>
#include <vector>

#include "Tyche/Events/Observer.h"

namespace tyche
{
	template<typename... Args>
	class Subject final
	{
	public:
		~Subject()
		{
			// Loop over a copy, since an observer can still try to remove itself
			const auto observers{ m_ObserverPtrs };
			for (const auto pObserver : observers)
			{
				pObserver->OnSubjectDestroy();
			}
		}

		void AddObserver(Observer<Args...>* pObserver)
		{
			m_ObserverPtrs.push_back(pObserver);
		}

		void RemoveObserver(Observer<Args...>* pObserver)
		{
			std::erase(m_ObserverPtrs, pObserver);
		}

		void Notify(Args... args)
		{
			// Loop over a copy, since an observer can add or remove observers while handling the event
			const auto observers{ m_ObserverPtrs };
			for (const auto pObserver : observers)
			{
				if (std::ranges::find(m_ObserverPtrs, pObserver) != m_ObserverPtrs.end())
					pObserver->HandleEvent(args...);
			}
		}


	private:
		std::vector<Observer<Args ...>*> m_ObserverPtrs;
	};
}

