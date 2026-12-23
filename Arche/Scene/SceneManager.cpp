#include "Arche/Scene/SceneManager.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "Arche/Scene/Scene.h"

using namespace arche;

SceneManager::SceneManager() = default;
SceneManager::~SceneManager() = default;

Scene* SceneManager::CreateScene(const std::string& name)
{
	m_pScenes.push_back(std::make_unique<Scene>(name));
	return m_pScenes.back().get();
}

void SceneManager::SetActiveScene(const std::string& name)
{
	const auto it{ std::ranges::find(m_pScenes, name, &Scene::GetName) };
	if (it == m_pScenes.end())
		throw std::runtime_error("There is no scene called " + name);

	m_pActiveScene = it->get();
}

void SceneManager::FixedUpdate()
{
	if (m_pActiveScene)
		m_pActiveScene->FixedUpdate();
}

void SceneManager::Update()
{
	if (m_pActiveScene)
		m_pActiveScene->Update();
}

void SceneManager::Render() const
{
	if (m_pActiveScene)
		m_pActiveScene->Render();
}

void SceneManager::UpdateCleanup()
{
	if (m_pActiveScene)
		m_pActiveScene->UpdateCleanup();

	// The objects of a scene can remove another scene while they are deleted, which then waits for the next time
	for (const Scene* pRemoved : std::exchange(m_pScenesToRemove, {}))
	{
		if (m_pActiveScene == pRemoved)
			m_pActiveScene = nullptr;
		std::erase_if(m_pScenes, [pRemoved](const auto& pScene) { return pScene.get() == pRemoved; });
	}
}

void SceneManager::RemoveAllScenes()
{
	m_pActiveScene = nullptr;
	m_pScenesToRemove.clear();
	m_pScenes.clear();
}
