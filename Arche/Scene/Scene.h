#pragma once
#include "Arche/Physics/CollisionGrid.h"
#include "Arche/Rendering/Color.h"
#include "Arche/Scene/Camera.h"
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

		Camera& GetCamera() { return m_Camera; }
		const Camera& GetCamera() const { return m_Camera; }

		// How light it is where no lamp shines. White is as light as everything was drawn, and then lamps make no difference.
		// With a time it changes slowly, for a sunset or a cloud.
		void SetAmbientLight(const Color& color, float seconds = 0.f);
		const Color& GetAmbientLight() const { return m_AmbientLight; }

		// What is behind everything. With an alpha of 0, that is the background color of the renderer.
		void SetBackgroundColor(const Color& color) { m_BackgroundColor = color; }
		const Color& GetBackgroundColor() const { return m_BackgroundColor; }

		// Without it, everything scrolls just as fast, so all of it stays where the scene file puts it.
		// Meant for tools such as the editor.
		void SetParallax(bool hasParallax) { m_HasParallax = hasParallax; }
		// Where the camera is for this root object, which depends on its scroll factor
		glm::vec2 GetCameraPosition(const GameObject& object) const;

		const std::string& GetName() const;
		void SetName(const std::string& name);

		std::vector<std::unique_ptr<GameObject>>& GetAllObjects() { return m_objects; }
		const std::vector<std::unique_ptr<GameObject>>& GetAllObjects() const { return m_objects; }

		// Everything with this name, also the children of other objects
		std::vector<GameObject*> FindAll(const std::string& name) const;
		// The first one with this name. Throws an error when there is none.
		GameObject* Find(const std::string& name) const;

		// The root objects in the order they are drawn, so the last one is in front of all others
		std::vector<GameObject*> GetRenderOrder() const;

		CollisionGrid& GetCollisionGrid() { return m_CollisionGrid; }

		~Scene();
		Scene(const Scene& other) = delete;
		Scene(Scene&& other) = delete;
		Scene& operator=(const Scene& other) = delete;
		Scene& operator=(Scene&& other) = delete;

	private: 

		void ApplyPendingChanges();
		void ApplyCamera(const GameObject* pObject) const;
		void UpdateAmbientLight();
		void RenderLighting(const std::vector<GameObject*>& pObjects) const;

		std::string m_name;
		CollisionGrid m_CollisionGrid{}; // Before the objects, because their colliders leave it when they are deleted
		std::vector<std::unique_ptr<GameObject>> m_objects{};

		Camera m_Camera{};
		Color m_AmbientLight{ 255, 255, 255, 255 };
		Color m_StartLight{ m_AmbientLight };
		Color m_EndLight{ m_AmbientLight };
		float m_LightTime{};
		float m_LightDuration{};

		Color m_BackgroundColor{ 0, 0, 0, 0 };
		bool m_HasParallax{ true };

		bool m_IsIterating{};
		std::vector<std::unique_ptr<GameObject>> m_PendingObjects{};
		std::vector<std::pair<GameObject*, GameObject*>> m_PendingParents{};
	};
}
