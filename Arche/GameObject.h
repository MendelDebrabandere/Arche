#pragma once
#include <memory>
#include <vector>
#include <iostream>

#include "RenderLayer.h"
#include "Transform.h"

namespace arche
{
	class Texture2D;
	class Component;
	class Scene;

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

		void RemoveDeadChildren();

		template <class T>
		T* AddComponent();

		template <class T>
		bool RemoveComponent();

		template <class T>
		T* GetComponent() const;

		template <class T>
		bool HasComponent() const;

	private:
		std::unique_ptr<GameObject> ReleaseChild(const GameObject* pChild);

		Scene* m_pScene{};
		GameObject* m_pParent{};
		std::vector<std::unique_ptr<GameObject>> m_pChildren{};

		Transform* m_pTransform{};

		std::vector<std::unique_ptr<Component>> m_Components{};

		RenderLayer m_RenderLayer{ RenderLayer::Background };
		float m_ScrollFactor{ 1.f };

		bool m_IsMarkedDead{};
	};




	template<class T>
	inline T* arche::GameObject::AddComponent()
	{
		static_assert(std::is_base_of<Component, T>(), "T needs to be derived from the Component class");

		if (HasComponent<T>())
		{
			std::cout << "Trying to add an already existing component\n";
			return nullptr;
		}

		std::unique_ptr<T> pComponent = std::make_unique<T>();
		pComponent->SetOwner(this);

		pComponent->Initialize();

		T* rawPtr = pComponent.get();
		m_Components.emplace_back(std::move(pComponent));

		return rawPtr;
	}

	template <class T>
	inline bool GameObject::RemoveComponent()
	{
		static_assert(std::is_base_of<Component, T>(), "T needs to be derived from the Component class");

		for (auto it = m_Components.begin(); it != m_Components.end(); ++it)
		{
			if (dynamic_cast<T*>(it->get()) != nullptr)
			{
				m_Components.erase(it);
				return true;
			}
		}
		return false;
	}

	template<class T>
	inline T* arche::GameObject::GetComponent() const
	{
		static_assert(std::is_base_of<Component, T>(), "T needs to be derived from the Component class");

		for (const auto& component : m_Components)
		{
			if (dynamic_cast<T*>(component.get()))
				return dynamic_cast<T*>(component.get());
		}

		return nullptr;
	}

	template <class T>
	inline bool arche::GameObject::HasComponent() const
	{
		static_assert(std::is_base_of<Component, T>(), "T needs to be derived from the Component class");

		for (const auto& component : m_Components)
		{
			if (dynamic_cast<T*>(component.get()))
				return true;
		}
		return false;
	}
}
