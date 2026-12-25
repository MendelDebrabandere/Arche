#pragma once
#include <string>

/**
 * How the panels call things.
 */
namespace tyche
{
	class Component;
	class GameObject;

	// "scroll_factor" becomes "Scroll Factor"
	std::string GetLabel(const std::string& propertyName);
	// Such as Sprite. Also works for a component that isn't in the ComponentRegistry.
	std::string GetLabel(const Component& component);
	// Such as "flower", or "Unnamed"
	std::string GetLabel(const GameObject& object);
}
