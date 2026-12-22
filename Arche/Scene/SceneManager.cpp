#include "Arche/Scene/SceneManager.h"

#include <algorithm>
#include <stdexcept>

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
}

void SceneManager::RemoveAllScenes()
{
	m_pActiveScene = nullptr;
	m_pScenes.clear();
}
