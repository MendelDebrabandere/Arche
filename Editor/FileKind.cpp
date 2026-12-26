#include "Editor/FileKind.h"

#include <algorithm>
#include <initializer_list>

using namespace tyche;

FileKind tyche::GetFileKind(const std::string& file)
{
	const auto endsWithAny = [&file](std::initializer_list<const char*> extensions)
		{
			return std::ranges::any_of(extensions, [&file](const char* extension) { return file.ends_with(extension); });
		};

	if (endsWithAny({ ".scene" })) return FileKind::Scene;
	if (endsWithAny({ ".png", ".jpg", ".bmp" })) return FileKind::Image;
	if (endsWithAny({ ".wav", ".ogg", ".mp3", ".flac" })) return FileKind::Sound;
	return FileKind::Other;
}
