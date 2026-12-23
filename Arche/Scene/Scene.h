#pragma once
#include "Arche/Physics/CollisionGrid.h"
#include "Arche/Scene/GameObject.h"

namespace arche
{
	class Scene final
	{
	public:
		explicit Scene(const std::string& name);

		void Add(std::unique_ptr<GameObject> object);
		void RemoveAll();

		// Hands over ownership of a root object, or returns nullptr if it isn't one
		std::unique_ptr<GameObject> Release(const GameObject* pObject);

		// True while the objects are being updated. New objects and parent changes wait until that is done.
		bool IsIterating() const { return m_IsIterating; }
		void DeferSetParent(GameObject* pObject, GameObject* pParent);

		GameObject* CreateGameObject();

		void FixedUpdate();
		void Update();
		void Render() const;

		void UpdateCleanup();

		// The top left corner of what the screen shows
		void SetCameraPosition(const glm::vec2& position) { m_CameraPosition = position; }
		const glm::vec2& GetCameraPosition() const { return m_CameraPosition; }

		const std::string& GetName() const;
		void SetName(const std::string& name);

		std::vector<std::unique_ptr<GameObject>>& GetAllObjects() { return m_objects; }
		CollisionGrid& GetCollisionGrid() { return m_CollisionGrid; }

		~Scene();
		Scene(const Scene& other) = delete;
		Scene(Scene&& other) = delete;
		Scene& operator=(const Scene& other) = delete;
		Scene& operator=(Scene&& other) = delete;

	private: 

		void ApplyPendingChanges();

		std::string m_name;
		CollisionGrid m_CollisionGrid{}; // Before the objects, because their colliders leave it when they are deleted
		std::vector<std::unique_ptr<GameObject>> m_objects{};

		glm::vec2 m_CameraPosition{};

		bool m_IsIterating{};
		std::vector<std::unique_ptr<GameObject>> m_PendingObjects{};
		std::vector<std::pair<GameObject*, GameObject*>> m_PendingParents{};
	};
}
