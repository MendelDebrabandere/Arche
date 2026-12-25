#pragma once
#include <compare>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <vector>

#include "Arche/Scene/RenderLayer.h"
#include "Arche/Scene/Transform.h"

namespace arche
{
	class Texture2D;
	class Component;
	class PropertyList;
	class Scene;

	// Where a scene file describes an object
	struct SceneSource
	{
		std::filesystem::path File{};
		size_t Index{}; // 0 for the first object in the file, 1 for the next one, and so on. A child counts too.

		auto operator<=>(const SceneSource& other) const = default;
	};

	class GameObject final
	{
	public:
		GameObject() = default;
		~GameObject() = default;
		GameObject(const GameObject& other) = delete;
		GameObject(GameObject&& other) = delete;
		GameObject& operator=(const GameObject& other) = delete;
		GameObject& operator=(GameObject&& other) = delete;

		void Init();
		void FixedUpdate();
		void Update();
		void Render() const;
		void RenderOwnLight() const;
		void RenderLight() const;

		// To find it in its scene. Names don't have to be unique.
		void SetName(const std::string& name) { m_Name = name; }
		const std::string& GetName() const { return m_Name; }

		Transform* GetTransform() const { return m_pTransform; }
		// Keeps the world position. Pass nullptr to make this a root object of the scene again.
		// When called during an update, the change happens at the end of that update.
		void SetParent(GameObject* pParent);
		GameObject* GetParent() const;
		const std::vector<std::unique_ptr<GameObject>>& GetChildren() const { return m_pChildren; }

		void Destroy();
		bool IsMarkedAsDead() const { return m_IsMarkedDead; }

		GameObject* CreateGameObject();

		void SetScene(Scene* pScene);
		Scene* GetScene() const { return m_pScene; }

		// Only matters for root objects
		void SetRenderLayer(RenderLayer layer) { m_RenderLayer = layer; }
		RenderLayer GetRenderLayer() const { return m_RenderLayer; }

		// Parallax: how far this moves when the camera moves. Far away things scroll slower than 1, and close ones faster.
		// Only matters for root objects outside of the interface layer
		void SetScrollFactor(float factor) { m_ScrollFactor = factor; }
		float GetScrollFactor() const { return m_ScrollFactor; }

		// While it isn't visible, it isn't drawn and neither are its children. They still update.
		void SetVisible(bool isVisible) { m_IsVisible = isVisible; }
		bool IsVisible() const { return m_IsVisible; }

		// Turn this off for what a component creates by itself, so that a saved scene doesn't have it twice
		void SetSaved(bool isSaved) { m_IsSaved = isSaved; }
		bool IsSaved() const { return m_IsSaved; }

		// Empty when it was made in code
		void SetSource(const SceneSource& source) { m_Source = source; }
		const std::optional<SceneSource>& GetSource() const { return m_Source; }

		// Lists what a scene file can change about the object itself, without its components
		void DescribeProperties(PropertyList& properties);

		void RemoveDeadChildren();

		const std::vector<std::unique_ptr<Component>>& GetComponents() const { return m_Components; }

		// An object can only have one of each. Adding a second one throws an error.
		template <class T>
		T* AddComponent();

		template <class T>
		T* GetOrAddComponent();

		template <class T>
		bool RemoveComponent();

		template <class T>
		T* GetComponent() const;

		template <class T>
		bool HasComponent() const;

	private:
		friend class GameObjectHandle;

		std::unique_ptr<GameObject> ReleaseChild(const GameObject* pChild);

		std::string m_Name{};
		Scene* m_pScene{};
		GameObject* m_pParent{};
		std::vector<std::unique_ptr<GameObject>> m_pChildren{};

		Transform* m_pTransform{};

		std::vector<std::unique_ptr<Component>> m_Components{};

		RenderLayer m_RenderLayer{ RenderLayer::Background };
		float m_ScrollFactor{ 1.f };

		bool m_IsVisible{ true };
		bool m_IsSaved{ true };
		std::optional<SceneSource> m_Source{};
		bool m_IsMarkedDead{};

		// Doesn't own anything. The handles watch it to know if this object is still there.
		std::shared_ptr<GameObject> m_pSelf{ this, [](GameObject*) {} };
	};


	template <class T>
	T* GameObject::AddComponent()
	{
		static_assert(std::is_base_of_v<Component, T>, "T needs to be derived from the Component class");

		if (HasComponent<T>())
			throw std::logic_error(std::string{ "This object already has a " } + typeid(T).name());

		auto pComponent{ std::make_unique<T>() };
		pComponent->SetOwner(this);
		pComponent->Initialize();

		T* pComponentPtr{ pComponent.get() };
		m_Components.push_back(std::move(pComponent));
		return pComponentPtr;
	}

	template <class T>
	T* GameObject::GetOrAddComponent()
	{
		T* pComponent{ GetComponent<T>() };
		return pComponent ? pComponent : AddComponent<T>();
	}

	template <class T>
	bool GameObject::RemoveComponent()
	{
		static_assert(!std::is_base_of_v<T, Transform>, "Every object needs its transform");

		const T* pComponent{ GetComponent<T>() };
		return std::erase_if(m_Components, [pComponent](const auto& pOther) { return pOther.get() == pComponent; }) > 0;
	}

	template <class T>
	T* GameObject::GetComponent() const
	{
		static_assert(std::is_base_of_v<Component, T>, "T needs to be derived from the Component class");

		for (const auto& pComponent : m_Components)
		{
			if (T* pFound{ dynamic_cast<T*>(pComponent.get()) })
				return pFound;
		}
		return nullptr;
	}

	template <class T>
	bool GameObject::HasComponent() const
	{
		return GetComponent<T>() != nullptr;
	}
}
