#pragma once

namespace tyche
{
	enum class Icon { Save, Add, Select, Move, ShowAll, Play, Stop };

	// Drawn with simple shapes, so there is no picture to load. The tooltip has the name and the keys of what it does.
	bool ShowIconButton(Icon icon, const char* tooltip, bool isEnabled = true, bool isActive = false);
}
