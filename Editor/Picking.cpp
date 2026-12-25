#include "Editor/Picking.h"

#include <ranges>
#include <glm/common.hpp>

#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/Scene.h"

using namespace tyche;

namespace
{
	void Add(std::optional<FloatRect>& total, const std::optional<FloatRect>& area)
	{
		if (!area) return;

		const glm::vec2 topLeft{ area->x, area->y };
		const glm::vec2 bottomRight{ area->x + area->w, area->y + area->h };
		const glm::vec2 first{ total ? glm::min(glm::vec2{ total->x, total->y }, topLeft) : topLeft };
		const glm::vec2 last{ total ? glm::max(glm::vec2{ total->x + total->w, total->y + total->h }, bottomRight) : bottomRight };
		total = { first.x, first.y, last.x - first.x, last.y - first.y };
	}

	void AddFamily(std::optional<FloatRect>& total, const GameObject& object)
	{
		Add(total, GetWorldArea(object));
		for (const auto& pChild : object.GetChildren())
			AddFamily(total, *pChild);
	}

	void AddMarkers(std::vector<GameObject*>& markers, GameObject& object)
	{
		if (GetWorldArea(object)) return;

		markers.push_back(&object);
		for (const auto& pChild : object.GetChildren())
			AddMarkers(markers, *pChild);
	}

	// Children are drawn after their parent, so they are in front of it
	GameObject* FindInFamily(GameObject& object, const glm::vec2& screenPosition)
	{
		if (!object.IsVisible() || object.IsMarkedAsDead()) return nullptr;

		for (const auto& pChild : object.GetChildren() | std::views::reverse)
		{
			if (GameObject* pFound{ FindInFamily(*pChild, screenPosition) })
				return pFound;
		}
		const auto area{ GetScreenArea(object) };
		return area && area->Contains(screenPosition) ? &object : nullptr;
	}
}

glm::vec2 tyche::WorldToScreen(const GameObject& object, const glm::vec2& position)
{
	const GameObject* pRoot{ &object };
	while (pRoot->GetParent())
		pRoot = pRoot->GetParent();

	const Scene& scene{ *object.GetScene() };
	const glm::vec2 screenSize{ Renderer::GetInstance().GetResolution() };
	const Camera::View view{ scene.GetCamera().GetView(screenSize) };
	return (position - scene.GetCameraPosition(*pRoot) - view.Center) * view.Zoom + screenSize / 2.f;
}

std::optional<FloatRect> tyche::GetWorldArea(const Scene& scene)
{
	std::optional<FloatRect> total{};
	for (const auto& pObject : scene.GetAllObjects())
	{
		if (pObject->GetRenderLayer() != RenderLayer::Interface)
			AddFamily(total, *pObject);
	}
	return total;
}

std::optional<FloatRect> tyche::GetWorldArea(const GameObject& object)
{
	std::optional<FloatRect> total{};
	for (const auto& pComponent : object.GetComponents())
		Add(total, pComponent->GetWorldArea());
	return total;
}

std::optional<FloatRect> tyche::GetScreenArea(const GameObject& object)
{
	const auto area{ GetWorldArea(object) };
	if (!area) return std::nullopt;

	const glm::vec2 topLeft{ WorldToScreen(object, { area->x, area->y }) };
	const glm::vec2 size{ WorldToScreen(object, { area->x + area->w, area->y + area->h }) - topLeft };
	return FloatRect{ topLeft.x, topLeft.y, size.x, size.y };
}

std::vector<GameObject*> tyche::GetMarkers(const Scene& scene)
{
	std::vector<GameObject*> markers{};
	for (const auto& pObject : scene.GetAllObjects())
		AddMarkers(markers, *pObject);
	return markers;
}

GameObject* tyche::FindObjectAt(const Scene& scene, const glm::vec2& screenPosition)
{
	for (GameObject* pObject : scene.GetRenderOrder() | std::views::reverse)
	{
		if (GameObject* pFound{ FindInFamily(*pObject, screenPosition) })
			return pFound;
	}
	return nullptr;
}
