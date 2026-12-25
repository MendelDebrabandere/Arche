#include "Tyche/Scene/Scene.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/Renderer.h"

using namespace tyche;

namespace
{
	void AddWithName(const std::vector<std::unique_ptr<GameObject>>& pObjects, const std::string& name, std::vector<GameObject*>& pFound)
	{
		for (const auto& pObject : pObjects)
		{
			if (pObject->GetName() == name)
				pFound.push_back(pObject.get());
			AddWithName(pObject->GetChildren(), name, pFound);
		}
	}
}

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

std::vector<GameObject*> Scene::FindAll(const std::string& name) const
{
	std::vector<GameObject*> pFound{};
	AddWithName(m_objects, name, pFound);
	AddWithName(m_PendingObjects, name, pFound);
	return pFound;
}

GameObject* Scene::Find(const std::string& name) const
{
	const std::vector<GameObject*> pFound{ FindAll(name) };
	if (pFound.empty())
		throw std::runtime_error("The scene " + m_name + " has no object called " + name);
	return pFound.front();
}

void Scene::FixedUpdate()
{
	m_CollisionGrid.RefreshAll();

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

	m_Camera.Update();
	UpdateAmbientLight();
	ApplyPendingChanges();
}

void Scene::SetAmbientLight(const Color& color, float seconds)
{
	m_StartLight = m_AmbientLight;
	m_EndLight = color;
	m_LightTime = 0.f;
	m_LightDuration = seconds;
	if (seconds <= 0.f)
		m_AmbientLight = color;
}

void Scene::UpdateAmbientLight()
{
	if (m_AmbientLight == m_EndLight) return;

	m_LightTime += Time::GetInstance().GetDelta();
	const float progress{ std::min(m_LightTime / m_LightDuration, 1.f) };
	const auto mix = [progress](std::uint8_t start, std::uint8_t end)
		{
			return static_cast<std::uint8_t>(std::lround(std::lerp(static_cast<float>(start), static_cast<float>(end), progress)));
		};
	m_AmbientLight = { mix(m_StartLight.r, m_EndLight.r), mix(m_StartLight.g, m_EndLight.g), mix(m_StartLight.b, m_EndLight.b), 255 };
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

std::vector<GameObject*> Scene::GetRenderOrder() const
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
	return pSortedObjects;
}

void Scene::Render() const
{
	std::vector<GameObject*> pSortedObjects{ GetRenderOrder() };

	// The interface is always readable, however dark the world is
	const auto isInterface = [](const GameObject* pObject) { return pObject->GetRenderLayer() == RenderLayer::Interface; };
	const std::vector<GameObject*> pInterface{ std::ranges::find_if(pSortedObjects, isInterface), pSortedObjects.end() };
	pSortedObjects.resize(pSortedObjects.size() - pInterface.size());

	const auto render = [this](const GameObject* pObject)
		{
			ApplyCamera(pObject);
			pObject->Render();
		};
	auto& renderer{ Renderer::GetInstance() };
	const Camera::View view{ m_Camera.GetView(renderer.GetResolution()) };
	const bool isZoomed{ view.Zoom > 1.f };
	if (isZoomed)
		renderer.BeginView();
	if (m_BackgroundColor.a > 0)
	{
		renderer.SetCameraPosition({});
		renderer.RenderRect({ 0, 0, renderer.GetResolution().x, renderer.GetResolution().y }, m_BackgroundColor);
	}
	std::ranges::for_each(pSortedObjects, render);
	RenderLighting(pSortedObjects);
	if (isZoomed)
		renderer.EndView(view.Center, view.Zoom);
	std::ranges::for_each(pInterface, render);
}

void Scene::RenderLighting(const std::vector<GameObject*>& pObjects) const
{
	if (m_AmbientLight == Color{ 255, 255, 255, 255 }) return;

	auto& renderer{ Renderer::GetInstance() };
	renderer.BeginLighting();
	for (const GameObject* pObject : pObjects)
	{
		ApplyCamera(pObject);
		pObject->RenderOwnLight();
	}
	for (const GameObject* pObject : pObjects)
	{
		ApplyCamera(pObject);
		pObject->RenderLight();
	}
	renderer.EndLighting(m_AmbientLight);
}

void Scene::ApplyCamera(const GameObject* pObject) const
{
	Renderer::GetInstance().SetCameraPosition(GetCameraPosition(*pObject));
}

glm::vec2 Scene::GetCameraPosition(const GameObject& object) const
{
	if (object.GetRenderLayer() == RenderLayer::Interface) return {};
	return m_HasParallax ? m_Camera.GetPosition() * object.GetScrollFactor() : m_Camera.GetPosition();
}

void Scene::UpdateCleanup()
{
	// Remove gameobjects from their container if they are marked as dead
	std::erase_if(m_objects, [](const auto& pGameObject) { return pGameObject->IsMarkedAsDead(); });

	for (const auto& object : m_objects)
	{
		object->RemoveDeadChildren();
	}
}

const std::string& tyche::Scene::GetName() const
{
	return m_name;
}

void tyche::Scene::SetName(const std::string& name)
{
	m_name = name;
}
