#pragma once
#include <filesystem>
#include <string>

namespace tyche
{
	// Exactly what is in the file, also the ends of the lines. Both throw an error when it doesn't work.
	std::string ReadTextFile(const std::filesystem::path& file);
	void WriteTextFile(const std::filesystem::path& file, const std::string& text);
}
