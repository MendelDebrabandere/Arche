#pragma once
#include <functional>
#include <map>
#include <string>
#include <typeindex>
#include <unordered_map>

#include "Arche/Core/Singleton.h"
#include "Arche/Scene/GameObject.h"

namespace arche
{
	/**
	 * Knows which component belongs to a name, so that a scene file can create it.
	 * The components of the engine are already in it, and a game adds its own.
	 */
	class ComponentRegistry final : public Singleton<ComponentRegistry>
	{
	public:
		template <typename T>
		void Register(const std::string& name)
		{
			m_Creators[name] = [](GameObject& object) -> Component* { return object.AddComponent<T>(); };
			m_Names[typeid(T)] = name;
		}

		// Both throw an error when it isn't registered
		Component* Add(GameObject& object, const std::string& name) const;
		const std::string& GetName(const Component& component) const;
		// Returns an empty text when it isn't registered
		std::string FindName(const Component& component) const;

		const std::map<std::string, std::function<Component*(GameObject&)>>& GetAll() const { return m_Creators; }

	private:
		friend class Singleton<ComponentRegistry>;
		ComponentRegistry();

		std::map<std::string, std::function<Component*(GameObject&)>> m_Creators{};
		std::unordered_map<std::type_index, std::string> m_Names{};
	};
}
