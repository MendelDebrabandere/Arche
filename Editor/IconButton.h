#pragma once
#include <glm/vec2.hpp>

namespace tyche
{
	enum class Icon { Save, Add, Select, Move, ShowAll, Play, Stop, Story, Folder, Scene, Image, Sound, Document };

	// Drawn with simple shapes, so there is no picture to load
	void DrawIcon(Icon icon, const glm::vec2& position, float size, bool isEnabled = true);

	// The tooltip has the name and the keys of what it does.
	bool ShowIconButton(Icon icon, const char* tooltip, bool isEnabled = true, bool isActive = false);
}
