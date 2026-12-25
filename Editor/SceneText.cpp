#include "Editor/SceneText.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace arche;

namespace
{
	std::string ReadFile(const std::filesystem::path& file)
	{
		std::ifstream stream{ file, std::ios::binary };
		if (!stream)
			throw std::runtime_error("Failed to open the scene " + file.string());

		std::ostringstream text{};
		text << stream.rdbuf();
		return text.str();
	}

	// An empty line or a comment belongs to nothing
	bool HasContent(const std::string& line)
	{
		const size_t start{ line.find_first_not_of(" \t") };
		return start != std::string::npos && line.compare(start, 2, "//") != 0;
	}

	size_t GetDepth(const std::string& line)
	{
		return line.find_first_not_of('\t');
	}

	std::string GetName(const std::string& line)
	{
		const size_t depth{ GetDepth(line) };
		return line.substr(depth, line.find(' ', depth) - depth);
	}
}

SceneText::SceneText(const std::filesystem::path& file)
	: m_File{ file }
	, m_SavedText{ ReadFile(file) }
{
	if (m_SavedText.find("\r\n") != std::string::npos)
		m_LineEnd = "\r\n";

	std::istringstream stream{ m_SavedText };
	for (std::string line{}; std::getline(stream, line);)
	{
		if (line.ends_with('\r'))
			line.pop_back();
		m_Lines.push_back(line);
	}
}

void SceneText::Set(const PropertyPath& path, const std::string& value)
{
	const size_t objectLine{ FindObject(path.Object.Index) };
	const size_t header{ path.Component.empty() ? objectLine : FindComponent(objectLine, path.Component) };
	const size_t depth{ GetDepth(m_Lines[header]) + 1 };
	const std::string text{ std::string(depth, '\t') + path.Property + (value.empty() ? "" : " ") + value };

	size_t last{ header };
	for (size_t i{ header + 1 }; i < m_Lines.size(); ++i)
	{
		if (!HasContent(m_Lines[i])) continue;

		// The properties come first, and then the components and children
		const std::string name{ GetName(m_Lines[i]) };
		if (GetDepth(m_Lines[i]) < depth) break;
		if (GetDepth(m_Lines[i]) > depth || name == "component" || name == "object") continue;

		if (name == path.Property)
		{
			m_Lines[i] = text;
			return;
		}
		last = i;
	}
	m_Lines.insert(m_Lines.begin() + static_cast<std::ptrdiff_t>(last) + 1, text);
}

void SceneText::Save()
{
	if (ReadFile(m_File) != m_SavedText)
		throw std::runtime_error(m_File.filename().string() + " was changed by another program, so it isn't saved");

	std::string text{};
	for (const std::string& line : m_Lines)
		text += line + m_LineEnd;

	std::ofstream stream{ m_File, std::ios::binary };
	stream << text;
	stream.close();
	if (!stream)
		throw std::runtime_error("Failed to save " + m_File.string());
	m_SavedText = text;
}

size_t SceneText::FindObject(size_t index) const
{
	for (size_t i{}, count{}; i < m_Lines.size(); ++i)
	{
		if (HasContent(m_Lines[i]) && GetName(m_Lines[i]) == "object" && count++ == index)
			return i;
	}
	throw std::runtime_error(m_File.filename().string() + " has fewer objects than the scene");
}

size_t SceneText::FindComponent(size_t objectLine, const std::string& component) const
{
	const size_t depth{ GetDepth(m_Lines[objectLine]) + 1 };
	const std::string text{ std::string(depth, '\t') + "component " + component };
	for (size_t i{ objectLine + 1 }; i < m_Lines.size(); ++i)
	{
		if (!HasContent(m_Lines[i])) continue;
		if (GetDepth(m_Lines[i]) < depth) break;
		if (m_Lines[i].substr(0, m_Lines[i].find_last_not_of(" \t") + 1) == text)
			return i;
	}
	throw std::runtime_error(m_File.filename().string() + " has no " + component + " for this object");
}
