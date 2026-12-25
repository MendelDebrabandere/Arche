#pragma once
#include <optional>
#include <vector>
#include <glm/vec2.hpp>

#include "Tyche/Core/Rect.h"

/**
 * Where objects are in the picture of the game, for clicking on them and drawing around them.
 */
namespace tyche
{
	class GameObject;
	class Scene;

	glm::vec2 WorldToScreen(const GameObject& object, const glm::vec2& position);

	// Everything in the scene together, except for the interface
	std::optional<FloatRect> GetWorldArea(const Scene& scene);
	// Everything that the object itself draws, in the world. Empty when its components don't draw anything with a fixed size.
	std::optional<FloatRect> GetWorldArea(const GameObject& object);
	std::optional<FloatRect> GetScreenArea(const GameObject& object);

	// Objects that nobody can see, such as a light or a place where something happens later. Without the ones that belong to
	// something that can be seen.
	std::vector<GameObject*> GetMarkers(const Scene& scene);

	// The one in front, or nullptr
	GameObject* FindObjectAt(const Scene& scene, const glm::vec2& screenPosition);
}
