#include "Editor/TextFile.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

std::string tyche::ReadTextFile(const std::filesystem::path& file)
{
	std::ifstream stream{ file, std::ios::binary };
	if (!stream)
		throw std::runtime_error("Failed to open " + file.string());

	std::ostringstream text{};
	text << stream.rdbuf();
	return text.str();
}

void tyche::WriteTextFile(const std::filesystem::path& file, const std::string& text)
{
	std::ofstream stream{ file, std::ios::binary };
	stream << text;
	stream.close();
	if (!stream)
		throw std::runtime_error("Failed to save " + file.string());
}
