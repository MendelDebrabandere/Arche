#include "Editor/Picking.h"

#include <ranges>
#include <glm/common.hpp>

#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/Scene.h"

using namespace arche;

namespace
{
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

glm::vec2 arche::WorldToScreen(const GameObject& object, const glm::vec2& position)
{
	const GameObject* pRoot{ &object };
	while (pRoot->GetParent())
		pRoot = pRoot->GetParent();

	const Camera& camera{ object.GetScene()->GetCamera() };
	const glm::vec2 screenSize{ Renderer::GetInstance().GetResolution() };
	const Camera::View view{ camera.GetView(screenSize) };
	return (position - camera.GetPosition() * pRoot->GetScrollFactor() - view.Center) * view.Zoom + screenSize / 2.f;
}

std::optional<FloatRect> arche::GetWorldArea(const GameObject& object)
{
	std::optional<FloatRect> total{};
	for (const auto& pComponent : object.GetComponents())
	{
		const auto area{ pComponent->GetWorldArea() };
		if (!area) continue;

		const glm::vec2 topLeft{ total ? glm::min(glm::vec2{ total->x, total->y }, { area->x, area->y }) : glm::vec2{ area->x, area->y } };
		const glm::vec2 end{ area->x + area->w, area->y + area->h };
		const glm::vec2 bottomRight{ total ? glm::max(glm::vec2{ total->x + total->w, total->y + total->h }, end) : end };
		total = { topLeft.x, topLeft.y, bottomRight.x - topLeft.x, bottomRight.y - topLeft.y };
	}
	return total;
}

std::optional<FloatRect> arche::GetScreenArea(const GameObject& object)
{
	const auto area{ GetWorldArea(object) };
	if (!area) return std::nullopt;

	const glm::vec2 topLeft{ WorldToScreen(object, { area->x, area->y }) };
	const glm::vec2 size{ WorldToScreen(object, { area->x + area->w, area->y + area->h }) - topLeft };
	return FloatRect{ topLeft.x, topLeft.y, size.x, size.y };
}

GameObject* arche::FindObjectAt(const Scene& scene, const glm::vec2& screenPosition)
{
	for (GameObject* pObject : scene.GetRenderOrder() | std::views::reverse)
	{
		if (pObject->GetRenderLayer() == RenderLayer::Interface) continue;
		if (GameObject* pFound{ FindInFamily(*pObject, screenPosition) })
			return pFound;
	}
	return nullptr;
}
