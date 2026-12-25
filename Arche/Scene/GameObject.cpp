#include "Arche/Core/ResourceManager.h"
#include "Arche/Scene/Component.h"
#include "Arche/Scene/GameObject.h"
#include "Arche/Scene/GameObjectHandle.h"
#include "Arche/Scene/PropertyList.h"
#include "Arche/Scene/Scene.h"

#include <algorithm>
#include <stdexcept>

using namespace arche;

namespace
{
	const std::vector<std::string> g_LayerNames{ "Background", "World", "Foreground", "Interface" };

	RenderLayer FindLayer(const std::string& name)
	{
		const auto it{ std::ranges::find(g_LayerNames, name) };
		if (it == g_LayerNames.end())
			throw std::runtime_error("there is no layer called " + name);

		return static_cast<RenderLayer>(it - g_LayerNames.begin());
	}
}

GameObjectHandle::GameObjectHandle(GameObject* pObject)
{
	if (pObject)
		m_pObject = pObject->m_pSelf;
}

void GameObject::Init()
{
	m_pTransform = AddComponent<Transform>();
}

// These loops use indices because a component can add components or children while they run.
// Destroyed objects are only removed at the end of the frame, but they shouldn't do anything anymore.
void GameObject::FixedUpdate()
{
	if (m_IsMarkedDead) return;

	for (size_t i{}; i < m_Components.size(); ++i)
	{
		m_Components[i]->FixedUpdate();
	}
	for (size_t i{}; i < m_pChildren.size(); ++i)
	{
		m_pChildren[i]->FixedUpdate();
	}
}

void GameObject::Update()
{
	if (m_IsMarkedDead) return;

	for (size_t i{}; i < m_Components.size(); ++i)
	{
		m_Components[i]->Update();
	}
	for (size_t i{}; i < m_pChildren.size(); ++i)
	{
		m_pChildren[i]->Update();
	}
}

void GameObject::Render() const
{
	if (!m_IsVisible) return;

	for (size_t i{}; i < m_Components.size(); ++i)
	{
		m_Components[i]->Render();
	}
	for (size_t i{}; i < m_pChildren.size(); ++i)
	{
		m_pChildren[i]->Render();
	}
}

void GameObject::RenderOwnLight() const
{
	if (!m_IsVisible) return;

	for (const auto& pComponent : m_Components)
		pComponent->RenderOwnLight();
	for (const auto& pChild : m_pChildren)
		pChild->RenderOwnLight();
}

void GameObject::RenderLight() const
{
	if (!m_IsVisible) return;

	for (const auto& pComponent : m_Components)
		pComponent->RenderLight();
	for (const auto& pChild : m_pChildren)
		pChild->RenderLight();
}

void GameObject::SetParent(GameObject* pParent)
{
	// The scene owns the root objects, so without one there is nothing to take ownership from
	if (!m_pScene || (pParent && pParent->m_pScene != m_pScene)) return;

	// Moving objects around while the scene loops over them would invalidate that loop
	if (m_pScene->IsIterating())
	{
		m_pScene->DeferSetParent(this, pParent);
		return;
	}

	if (pParent == m_pParent) return;

	// An object can't be attached to itself or to one of its own descendants
	for (const GameObject* pAncestor{ pParent }; pAncestor; pAncestor = pAncestor->m_pParent)
	{
		if (pAncestor == this) return;
	}

	const glm::vec2 worldPos{ m_pTransform->GetWorldPosition() };

	std::unique_ptr<GameObject> pSelf{ m_pParent ? m_pParent->ReleaseChild(this) : m_pScene->Release(this) };
	if (!pSelf) return;

	m_pParent = pParent;

	if (pParent)
		pParent->m_pChildren.push_back(std::move(pSelf));
	else
		m_pScene->Add(std::move(pSelf));

	// Stay at the same place in the world
	m_pTransform->SetLocalPosition(pParent ? worldPos - pParent->GetTransform()->GetWorldPosition() : worldPos);
}

GameObject* GameObject::GetParent() const
{
	return m_pParent;
}

std::unique_ptr<GameObject> GameObject::ReleaseChild(const GameObject* pChild)
{
	const auto it{ std::ranges::find(m_pChildren, pChild, &std::unique_ptr<GameObject>::get) };
	if (it == m_pChildren.end()) return nullptr;

	auto pReleased{ std::move(*it) };
	m_pChildren.erase(it);
	return pReleased;
}

void GameObject::SetScene(Scene* pScene)
{
	m_pScene = pScene;

	for (const auto& child : m_pChildren)
	{
		child->SetScene(pScene);
	}
}

void GameObject::RemoveDeadChildren()
{
	std::erase_if(m_pChildren, [](const auto& pChild) { return pChild->IsMarkedAsDead(); });

	for (const auto& child : m_pChildren)
	{
		child->RemoveDeadChildren();
	}
}

void GameObject::Destroy()
{
	m_IsMarkedDead = true;
	m_pSelf.reset();

	// Destroy all children
	for (const auto& child : m_pChildren)
	{
		child->Destroy();
	}
}

GameObject* GameObject::CreateGameObject()
{
	auto pGameObject{ std::make_unique<GameObject>() };
	pGameObject->Init();

	const auto pGameObjectPtr{ pGameObject.get() };

	pGameObject->m_pParent = this;
	pGameObject->m_pScene = m_pScene;
	m_pChildren.push_back(std::move(pGameObject));

	return pGameObjectPtr;
}

void GameObject::DescribeProperties(PropertyList& properties)
{
	properties.Add("position", m_pTransform->GetLocalPosition(), [this](const glm::vec2& position) { m_pTransform->SetLocalPosition(position); });
	properties.AddChoice("layer", g_LayerNames.at(static_cast<size_t>(m_RenderLayer)), g_LayerNames, [this](const std::string& name) { SetRenderLayer(FindLayer(name)); });
	properties.Add("scroll_factor", m_ScrollFactor);
	properties.Add("visible", m_IsVisible);
}
