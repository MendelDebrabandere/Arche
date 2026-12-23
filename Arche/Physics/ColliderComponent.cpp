#include "Arche/Physics/ColliderComponent.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "Arche/Physics/CollisionGrid.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/GameObject.h"
#include "Arche/Scene/PropertyList.h"
#include "Arche/Scene/Scene.h"

using namespace arche;

namespace
{
	const GameObject* GetRoot(const GameObject* pObject)
	{
		while (pObject->GetParent())
			pObject = pObject->GetParent();
		return pObject;
	}
}

ColliderComponent::~ColliderComponent()
{
	if (m_pGrid)
		m_pGrid->Remove(this);
}

void ColliderComponent::Initialize()
{
	Scene* pScene{ m_pOwner->GetScene() };
	if (!pScene)
		throw std::logic_error("Add an object to a scene before giving it a ColliderComponent");

	m_pGrid = &pScene->GetCollisionGrid();
	m_pGrid->Add(this);
}

void ColliderComponent::FixedUpdate()
{
	if (!m_OverlapFunction) return;

	for (const ColliderComponent* pOther : FindNearby())
	{
		// The function can destroy this object or the others, and then they don't count anymore
		if (m_pOwner->IsMarkedAsDead()) return;

		if (CanTouch(pOther) && GetOverlap(pOther))
			m_OverlapFunction(pOther->GetOwner());
	}
}

void ColliderComponent::Render() const
{
	if (!m_IsRendering) return;

	constexpr Color color{ 255, 0, 0, 90 };
	const glm::ivec2 position{ GetPosition() };
	const glm::ivec2 size{ m_Size };
	Renderer::GetInstance().RenderRect({ position.x, position.y, size.x, size.y }, color);
}

void ColliderComponent::SetSize(const glm::vec2& size)
{
	m_Size = size;
	m_pGrid->Refresh(this);
}

const glm::vec2& ColliderComponent::GetPosition() const
{
	return m_pOwner->GetTransform()->GetWorldPosition();
}

FloatRect ColliderComponent::GetBox() const
{
	const glm::vec2& position{ GetPosition() };
	return { position.x, position.y, m_Size.x, m_Size.y };
}

void ColliderComponent::SetLayers(std::uint32_t layers, std::uint32_t collidesWith)
{
	m_Layers = layers;
	m_CollidesWith = collidesWith;
}

void ColliderComponent::SetOverlapFunction(std::function<void(GameObject*)> overlapFunction)
{
	m_OverlapFunction = std::move(overlapFunction);
}

std::optional<ColliderComponent::Overlap> ColliderComponent::GetOverlap(const ColliderComponent* pOther) const
{
	const glm::vec2& position{ GetPosition() };
	const glm::vec2& otherPosition{ pOther->GetPosition() };

	const Overlap sides[]{
		{ Side::Left, otherPosition.x + pOther->m_Size.x - position.x },
		{ Side::Right, position.x + m_Size.x - otherPosition.x },
		{ Side::Top, otherPosition.y + pOther->m_Size.y - position.y },
		{ Side::Bottom, position.y + m_Size.y - otherPosition.y } };

	const Overlap& smallest{ *std::ranges::min_element(sides, {}, &Overlap::Depth) };
	if (smallest.Depth < 0.f) return {};
	return smallest;
}

std::vector<ColliderComponent*> ColliderComponent::FindNearby()
{
	m_pGrid->Refresh(this);
	return m_pGrid->FindNearby(this);
}

bool ColliderComponent::CanTouch(const ColliderComponent* pOther) const
{
	return m_pGrid->Contains(pOther)
		&& (m_CollidesWith & pOther->m_Layers) && (pOther->m_CollidesWith & m_Layers)
		&& !pOther->m_pOwner->IsMarkedAsDead()
		&& GetRoot(m_pOwner) != GetRoot(pOther->m_pOwner);
}

void ColliderComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("size", m_Size, [this](const glm::vec2& size) { SetSize(size); });
	properties.Add("layers", m_Layers);
	properties.Add("collides_with", m_CollidesWith);
	properties.Add("blocking_light", m_IsBlockingLight);
	properties.Add("rendering", m_IsRendering);
}
