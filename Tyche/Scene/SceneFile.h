#pragma once
#include <filesystem>
#include <functional>
#include <string>

/**
 * A scene as a text file. Everything has its own line, and what belongs to it comes below that with one more tab in front:
 *
 * // The biggest tree
 * object tree
 *	position 36 134
 *	layer World
 *	component Shadow
 *		width 26
 *	component Sprite
 *		texture tree.png
 *		offset -24 -58
 *	object nest
 *		position 4 -40
 *
 * An object can have a position, layer, scroll_factor and visible. A component has the properties that it describes in
 * DescribeProperties, and the ComponentRegistry has its name. Whatever isn't in the file keeps its normal value.
 * The scene itself can have an ambient_light and a background_color.
 */
namespace tyche
{
	class Scene;

	// Adds everything in the file to the scene. A mistake throws an error with the line it is on.
	void LoadScene(Scene& scene, const std::filesystem::path& file);

	// For a tool that changes scenes. Both can be empty.
	struct SceneLoadHooks
	{
		std::function<std::string(const std::filesystem::path& file)> Read{}; // Returns the text to use instead of what is in the file
		std::function<void(Scene& scene, const std::filesystem::path& file)> OnLoaded{};
	};
	void SetSceneLoadHooks(const SceneLoadHooks& hooks);

	// Comments aren't kept. Throws an error when the scene has a component that isn't in the ComponentRegistry.
	void SaveScene(const Scene& scene, const std::filesystem::path& file);
}
