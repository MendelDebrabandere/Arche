#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Arche/Core/Singleton.h"

namespace arche
{
	class Scene;

	class SceneManager final : public Singleton<SceneManager>
	{
	public:
		~SceneManager() override;

		Scene* CreateScene(const std::string& name);
		void SetActiveScene(const std::string& name);
		void SetActiveScene(Scene* pScene) { m_pActiveScene = pScene; }

		// The only scene that updates and renders, or nullptr
		Scene* GetActiveScene() const { return m_pActiveScene; }

		void FixedUpdate();
		void Update();
		void Render() const;
		void UpdateCleanup();

		// Can be called at any moment, also by the scene itself. It is deleted together with the destroyed objects,
		// before the next picture is drawn. Input commands that use its objects have to be removed too.
		void RemoveScene(Scene* pScene) { m_pScenesToRemove.push_back(pScene); }

		// Right away, so not from inside a scene
		void RemoveAllScenes();

	private:
		friend class Singleton<SceneManager>;
		SceneManager();

		std::vector<std::unique_ptr<Scene>> m_pScenes{};
		std::vector<Scene*> m_pScenesToRemove{};
		Scene* m_pActiveScene{};
	};
}
