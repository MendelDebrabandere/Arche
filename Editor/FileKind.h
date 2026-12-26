#pragma once
#include <string>

namespace tyche
{
	// In the order of the content browser
	enum class FileKind { Folder, Scene, Image, Sound, Other };

	// Looks at the end of the name
	FileKind GetFileKind(const std::string& file);
}
