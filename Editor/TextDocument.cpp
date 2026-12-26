#include "Editor/TextDocument.h"

#include <algorithm>
#include <stdexcept>
#include <imgui.h>

#include "Tyche/Core/ResourceManager.h"
#include "Editor/Fields.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/TextFile.h"

using namespace tyche;

namespace
{
	void Replace(std::string& text, const std::string& from, const std::string& to)
	{
		for (size_t i{ text.find(from) }; i != std::string::npos; i = text.find(from, i + to.size()))
			text.replace(i, from.size(), to);
	}
}

TextDocument::TextDocument(const std::string& file)
	: Document{ file }
	, m_Path{ ResourceManager::GetInstance().GetFullPath(file) }
{
	Read();
}

void TextDocument::Show()
{
	// The commas of a table are easier to follow when a line stays one line
	const bool isTable{ GetFile().ends_with(".csv") };
	const float barHeight{ ImGui::GetFrameHeightWithSpacing() };
	ShowTextArea("##Text", m_Text, m_Cursor, { -1.f, -barHeight }, !isTable);

	const auto end{ m_Text.begin() + std::min(static_cast<std::ptrdiff_t>(m_Cursor), static_cast<std::ptrdiff_t>(m_Text.size())) };
	const auto line{ std::count(m_Text.begin(), end, '\n') + 1 };
	ImGui::TextDisabled("Line %d", static_cast<int>(line));
}

void TextDocument::Save()
{
	if (!HasUnsavedChanges()) return;
	if (ReadTextFile(m_Path) != m_FileText)
		throw std::runtime_error(GetFile() + " was changed by another program, so it isn't saved");

	std::string text{ m_Text };
	if (m_HasWindowsLines)
		Replace(text, "\n", "\r\n");
	WriteTextFile(m_Path, text);
	m_FileText = text;
	m_SavedText = m_Text;
}

void TextDocument::Reload()
{
	if (!HasUnsavedChanges())
		Read();
}

void TextDocument::Read()
{
	const std::string text{ ReadTextFile(m_Path) };
	if (text.find('\0') != std::string::npos)
		throw std::runtime_error("The editor can't show " + GetFile());

	m_FileText = text;
	m_HasWindowsLines = text.find("\r\n") != std::string::npos;
	m_Text = text;
	Replace(m_Text, "\r\n", "\n");
	m_SavedText = m_Text;
}
