#include "Scene.h"

#include <algorithm>

#include "Renderer.h"

using namespace arche;

unsigned int Scene::m_idCounter = 0;

Scene::Scene(const std::string& name) : m_name(name) {}

Scene::~Scene() = default;

void Scene::Add(std::unique_ptr<GameObject> object)
{
	object->SetScene(this);

	// Adding to m_objects while looping over it would invalidate that loop
	if (m_IsIterating)
		m_PendingObjects.emplace_back(std::move(object));
	else
		m_objects.emplace_back(std::move(object));
}

std::unique_ptr<GameObject> Scene::Release(const GameObject* pObject)
{
	const auto it{ std::ranges::find(m_objects, pObject, &std::unique_ptr<GameObject>::get) };
	if (it == m_objects.end()) return nullptr;

	auto pReleased{ std::move(*it) };
	m_objects.erase(it);
	return pReleased;
}

void Scene::DeferSetParent(GameObject* pObject, GameObject* pParent)
{
	m_PendingParents.emplace_back(pObject, pParent);
}

void Scene::Remove(std::unique_ptr<GameObject> object)
{
	m_objects.erase(std::remove(m_objects.begin(), m_objects.end(), object), m_objects.end());
}

void Scene::RemoveAll()
{
	if (m_IsIterating)
	{
		// Let UpdateCleanup remove them once the loop is done
		for (const auto& object : m_objects)
			object->Destroy();
		for (const auto& object : m_PendingObjects)
			object->Destroy();
		return;
	}

	m_objects.clear();
}

GameObject* Scene::CreateGameObject()
{
	auto pGameObject{ std::make_unique<GameObject>() };
	pGameObject->Init();

	GameObject* pGameObjectPtr{ pGameObject.get() };

	Add(std::move(pGameObject));
	return pGameObjectPtr;
}

void Scene::FixedUpdate()
{
	m_IsIterating = true;
	for (auto& object : m_objects)
	{
		object->FixedUpdate();
	}
	m_IsIterating = false;

	ApplyPendingChanges();
}

void Scene::Update()
{
	m_IsIterating = true;
	for(auto& object : m_objects)
	{
		object->Update();
	}
	m_IsIterating = false;

	ApplyPendingChanges();
}

void Scene::ApplyPendingChanges()
{
	for (auto& object : m_PendingObjects)
	{
		m_objects.emplace_back(std::move(object));
	}
	m_PendingObjects.clear();

	for (const auto& [pObject, pParent] : m_PendingParents)
	{
		pObject->SetParent(pParent);
	}
	m_PendingParents.clear();
}

void Scene::Render() const
{
	std::vector<GameObject*> pSortedObjects{};
	for (const auto& object : m_objects)
	{
		pSortedObjects.push_back(object.get());
	}

	std::ranges::stable_sort(pSortedObjects, [](const GameObject* pLeft, const GameObject* pRight)
		{
			if (pLeft->GetRenderLayer() != pRight->GetRenderLayer())
				return pLeft->GetRenderLayer() < pRight->GetRenderLayer();

			return pLeft->GetRenderLayer() == RenderLayer::World
				&& pLeft->GetTransform()->GetWorldPosition().y < pRight->GetTransform()->GetWorldPosition().y;
		});

	auto& renderer{ Renderer::GetInstance() };
	for (const GameObject* pObject : pSortedObjects)
	{
		const float scrollFactor{ pObject->GetRenderLayer() == RenderLayer::Interface ? 0.f : pObject->GetScrollFactor() };
		renderer.SetCameraPosition(m_CameraPosition * scrollFactor);
		pObject->Render();
	}
}

void Scene::UpdateCleanup()
{
	// Remove gameobjects from their container if they are marked as dead
	m_objects.erase(std::remove_if(begin(m_objects), end(m_objects), [](const auto& pGameObject)
		{
			return pGameObject->IsMarkedAsDead();
		}), end(m_objects));

	for (const auto& object : m_objects)
	{
		object->RemoveDeadChildren();
	}
}

const std::string& arche::Scene::GetName() const
{
	return m_name;
}

void arche::Scene::SetName(const std::string& name)
{
	m_name = name;
}
