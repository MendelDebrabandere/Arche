#include "Editor/DialogueText.h"

#include <algorithm>
#include <iterator>
#include <sstream>
#include <stdexcept>

#include "Editor/TextFile.h"

using namespace tyche;

namespace
{
	constexpr const char* g_Whitespace{ " \t" };

	std::string Trim(const std::string& text)
	{
		const size_t first{ text.find_first_not_of(g_Whitespace) };
		if (first == std::string::npos) return {};

		return text.substr(first, text.find_last_not_of(g_Whitespace) - first + 1);
	}

	bool IsComment(const std::string& text)
	{
		return Trim(text).starts_with("//");
	}
}

DialogueText::DialogueText(const std::filesystem::path& file)
	: m_File{ file }
{
	Read();
}

void DialogueText::Read()
{
	m_FileText = ReadTextFile(m_File);
	m_LineEnd = m_FileText.find("\r\n") != std::string::npos ? "\r\n" : "\n";

	m_Lines.clear();
	std::istringstream stream{ m_FileText };
	for (std::string text{}; std::getline(stream, text);)
	{
		if (text.ends_with('\r'))
			text.pop_back();
		m_Lines.push_back(ParseLine(text));
	}
	m_SavedText = GetText(); // The last line can miss its end
	m_HasChanges = false;
	FindSections();
}

std::string DialogueText::GetText() const
{
	std::string text{};
	for (const Line& line : m_Lines)
		text += line.Text + m_LineEnd;
	return text;
}

DialogueText::Line DialogueText::ParseLine(const std::string& text)
{
	const std::string content{ Trim(text) };
	if (content.empty() || IsComment(content)) return { text };
	if (content.starts_with('#')) return { text, SectionStart{ Trim(content.substr(1)) } };

	try
	{
		if (content.starts_with('?')) return { text, DialogueScript::ParseChoice(content) };

		Line line{ text };
		std::visit([&line]<typename T>(const T& step)
			{
				// Several choices are one step, but each of them is a line
				if constexpr (!std::is_same_v<T, DialogueChoices>)
					line.Meaning = step;
			}, DialogueScript::ParseStep(content));
		return line;
	}
	catch (const std::exception& error)
	{
		return { text, {}, error.what() };
	}
}

void DialogueText::FindSections()
{
	m_Sections.clear();
	for (size_t i{}; i < m_Lines.size(); ++i)
	{
		if (const auto pStart{ std::get_if<SectionStart>(&m_Lines[i].Meaning) })
			m_Sections.push_back({ pStart->Name, i, m_Lines.size() });
	}

	for (size_t i{}; i < m_Sections.size(); ++i)
	{
		Section& section{ m_Sections[i] };
		if (i + 1 < m_Sections.size())
		{
			section.End = m_Sections[i + 1].Start;
			while (section.End > section.Start + 1 && IsComment(m_Lines[section.End - 1].Text))
				--section.End;
		}
		while (section.End > section.Start + 1 && Trim(m_Lines[section.End - 1].Text).empty())
			--section.End;
	}
}

void DialogueText::Replace(size_t start, size_t count, const std::vector<std::string>& texts)
{
	std::vector<Line> lines{};
	std::ranges::transform(texts, std::back_inserter(lines), ParseLine);

	const auto itStart{ m_Lines.begin() + static_cast<std::ptrdiff_t>(start) };
	m_Lines.insert(m_Lines.erase(itStart, itStart + static_cast<std::ptrdiff_t>(count)), lines.begin(), lines.end());
	m_HasChanges = GetText() != m_SavedText;
	FindSections();
}

std::string DialogueText::WriteLine(const DialogueLine& line)
{
	const std::string expression{ line.Expression.empty() ? "" : " (" + line.Expression + ")" };
	return line.Speaker + expression + ": " + Trim(line.Text);
}

std::string DialogueText::WriteChoice(const std::string& line, const std::string& text)
{
	// After the ? and the [mark], and before the -> or -x
	size_t start{ line.find_first_not_of(g_Whitespace, line.find('?') + 1) };
	if (start != std::string::npos && line[start] == '[')
		start = line.find_first_not_of(g_Whitespace, line.find(']', start) + 1);

	const size_t arrow{ line.rfind("->") };
	const size_t end{ arrow == std::string::npos ? line.rfind("-x") : arrow };
	return line.substr(0, start) + Trim(text) + " " + line.substr(end);
}

void DialogueText::Save()
{
	if (!m_HasChanges) return;
	if (ReadTextFile(m_File) != m_FileText)
		throw std::runtime_error(m_File.filename().string() + " was changed by another program, so it isn't saved");

	m_SavedText = GetText();
	WriteTextFile(m_File, m_SavedText);
	m_FileText = m_SavedText;
	m_HasChanges = false;
}

bool DialogueText::Reload()
{
	if (m_HasChanges || ReadTextFile(m_File) == m_FileText) return false;

	Read();
	return true;
}
