#include "Editor/SceneText.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace tyche;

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

	// Everything after the name
	std::string GetValue(const std::string& line)
	{
		const size_t space{ line.find(' ', GetDepth(line)) };
		return space == std::string::npos ? "" : line.substr(space + 1);
	}

	std::string CreateLine(size_t depth, const std::string& name, const std::string& value)
	{
		return std::string(depth, '\t') + name + (value.empty() ? "" : " ") + value;
	}
}

SceneText::SceneText(const std::filesystem::path& file)
	: m_File{ file }
	, m_SavedText{ ReadFile(file) }
{
	if (m_SavedText.find("\r\n") != std::string::npos)
		m_LineEnd = "\r\n";

	std::istringstream stream{ m_SavedText };
	for (std::string text{}; std::getline(stream, text);)
	{
		if (text.ends_with('\r'))
			text.pop_back();

		m_Lines.push_back({ text });
		if (HasContent(text) && GetName(text) == "object")
			m_Lines.back().ObjectId = m_NextId++;
	}
	m_SavedText = GetText(); // The last line can miss its end
}

std::string SceneText::GetText() const
{
	std::string text{};
	for (const Line& line : m_Lines)
		text += line.Text + m_LineEnd;
	return text;
}

std::vector<size_t> SceneText::GetObjectIds() const
{
	std::vector<size_t> ids{};
	for (const Line& line : m_Lines)
	{
		if (line.ObjectId)
			ids.push_back(*line.ObjectId);
	}
	return ids;
}

std::optional<std::string> SceneText::SetValue(const PropertyPath& path, const std::optional<std::string>& value)
{
	const size_t objectLine{ FindObject(path.Object.Id) };
	const size_t header{ path.Component.empty() ? objectLine : FindComponent(objectLine, path.Component) };
	const size_t depth{ GetDepth(m_Lines[header].Text) + 1 };

	if (path.Component.empty() && path.Property == PropertyPath::Name)
	{
		const std::string before{ GetValue(m_Lines[header].Text) };
		m_Lines[header].Text = CreateLine(depth - 1, "object", value.value_or(""));
		return before;
	}

	size_t last{ header };
	for (size_t i{ header + 1 }; i < m_Lines.size(); ++i)
	{
		const std::string& text{ m_Lines[i].Text };
		if (!HasContent(text)) continue;
		if (GetDepth(text) < depth) break;

		// The new line comes after the other properties, and before the components and children
		const std::string name{ GetName(text) };
		if (GetDepth(text) > depth || name == "component" || name == "object") continue;

		if (name == path.Property)
		{
			const std::string before{ GetValue(text) };
			if (value)
				m_Lines[i].Text = CreateLine(depth, path.Property, *value);
			else
				m_Lines.erase(m_Lines.begin() + static_cast<std::ptrdiff_t>(i));
			return before;
		}
		last = i;
	}

	if (value)
		m_Lines.insert(m_Lines.begin() + static_cast<std::ptrdiff_t>(last) + 1, { CreateLine(depth, path.Property, *value) });
	return std::nullopt;
}

SceneText::Block SceneText::CreateObject(const std::vector<std::string>& lines)
{
	Block block{ m_Lines.size() };
	if (!m_Lines.empty() && !m_Lines.back().Text.empty())
		block.Lines.push_back({});
	for (const std::string& line : lines)
		block.Lines.push_back({ line, GetName(line) == "object" ? std::optional<size_t>{ 0 } : std::nullopt });
	SetNewIds(block);
	return block;
}

SceneText::Block SceneText::CopyObject(size_t id)
{
	Block block{ GetObject(id) };
	const bool isRoot{ GetDepth(m_Lines[FindObject(id)].Text) == 0 };
	block.Start += block.Lines.size();
	if (isRoot && !block.Lines.front().Text.empty())
		block.Lines.insert(block.Lines.begin(), Line{});
	SetNewIds(block);
	return block;
}

SceneText::Block SceneText::GetObject(size_t id) const
{
	const size_t start{ FindObject(id) };
	const size_t depth{ GetDepth(m_Lines[start].Text) };

	size_t end{ start + 1 };
	for (size_t i{ end }; i < m_Lines.size(); ++i)
	{
		if (!HasContent(m_Lines[i].Text)) continue;
		if (GetDepth(m_Lines[i].Text) <= depth) break;
		end = i + 1;
	}

	// Also takes the empty line above it, so that there aren't two when it is gone
	const size_t first{ start > 0 && m_Lines[start - 1].Text.empty() ? start - 1 : start };
	return { first, { m_Lines.begin() + static_cast<std::ptrdiff_t>(first), m_Lines.begin() + static_cast<std::ptrdiff_t>(end) } };
}

void SceneText::Insert(const Block& block)
{
	m_Lines.insert(m_Lines.begin() + static_cast<std::ptrdiff_t>(block.Start), block.Lines.begin(), block.Lines.end());
}

void SceneText::Remove(const Block& block)
{
	const auto first{ m_Lines.begin() + static_cast<std::ptrdiff_t>(block.Start) };
	m_Lines.erase(first, first + static_cast<std::ptrdiff_t>(block.Lines.size()));
}

bool SceneText::IsOutdated() const
{
	return SceneText{ m_File }.m_SavedText != m_SavedText;
}

void SceneText::Save()
{
	if (IsOutdated())
		throw std::runtime_error(m_File.filename().string() + " was changed by another program, so it isn't saved");

	const std::string text{ GetText() };
	std::ofstream stream{ m_File, std::ios::binary };
	stream << text;
	stream.close();
	if (!stream)
		throw std::runtime_error("Failed to save " + m_File.string());
	m_SavedText = text;
}

void SceneText::SetNewIds(Block& block)
{
	for (Line& line : block.Lines)
	{
		if (line.ObjectId)
			line.ObjectId = m_NextId++;
	}
}

size_t SceneText::FindObject(size_t id) const
{
	for (size_t i{}; i < m_Lines.size(); ++i)
	{
		if (m_Lines[i].ObjectId == id)
			return i;
	}
	throw std::runtime_error("The object isn't in " + m_File.filename().string() + " anymore");
}

size_t SceneText::FindComponent(size_t objectLine, const std::string& component) const
{
	const size_t depth{ GetDepth(m_Lines[objectLine].Text) + 1 };
	for (size_t i{ objectLine + 1 }; i < m_Lines.size(); ++i)
	{
		const std::string& text{ m_Lines[i].Text };
		if (!HasContent(text)) continue;
		if (GetDepth(text) < depth) break;
		if (GetDepth(text) == depth && GetName(text) == "component" && GetValue(text.substr(0, text.find_last_not_of(" \t") + 1)) == component)
			return i;
	}
	throw std::runtime_error(m_File.filename().string() + " has no " + component + " for this object");
}
