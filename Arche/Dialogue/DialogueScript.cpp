#include "Arche/Dialogue/DialogueScript.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace arche;

namespace
{
	const std::string g_Arrow{ "->" };
	const std::string g_Lock{ "-x" }; // Instead of the arrow
	const std::string g_If{ " if " };

	std::string Trim(const std::string& text)
	{
		const std::string whitespace{ " \t\r" };
		const size_t first{ text.find_first_not_of(whitespace) };
		if (first == std::string::npos) return {};

		return text.substr(first, text.find_last_not_of(whitespace) - first + 1);
	}

	// Takes the text between two brackets at the front of the line, if there is any
	std::string TakeBrackets(std::string& line, char open, char close)
	{
		const size_t end{ line.find(close) };
		if (line.empty() || line.front() != open || end == std::string::npos) return {};

		const std::string content{ Trim(line.substr(1, end - 1)) };
		line = Trim(line.substr(end + 1));
		return content;
	}

	// Reads what comes after an arrow: a section, and maybe a condition
	DialogueJump ParseJump(const std::string& text)
	{
		const size_t end{ text.find(g_If) };
		if (end == std::string::npos) return { Trim(text) };

		return { Trim(text.substr(0, end)), DialogueMemory::ParseCondition(text.substr(end + g_If.size())) };
	}
}

DialogueScript::DialogueScript(const std::vector<std::string>& fullPaths)
{
	for (const std::string& fullPath : fullPaths)
	{
		AddFile(fullPath);
	}
	CheckSectionsExist();
}

void DialogueScript::AddFile(const std::string& fullPath)
{
	std::ifstream file{ fullPath };
	if (!file)
		throw std::runtime_error("Failed to open dialogue: " + fullPath);

	DialogueSection* pSection{};
	std::string line{};
	for (int lineNumber{ 1 }; std::getline(file, line); ++lineNumber)
	{
		line = Trim(line);
		if (line.empty() || line.starts_with("//")) continue;

		const std::string location{ fullPath + ", line " + std::to_string(lineNumber) };

		try
		{
			if (line.starts_with('#'))
			{
				const auto [it, isNew]{ m_Sections.try_emplace(Trim(line.substr(1))) };
				if (!isNew)
					throw std::runtime_error("There already is a section called " + it->first);

				pSection = &it->second;
				continue;
			}

			if (!pSection)
				throw std::runtime_error("The file has to start with a # section");

			if (!line.starts_with('?'))
			{
				pSection->push_back(ParseStep(line, location));
				continue;
			}

			// Choices that follow each other belong together
			if (pSection->empty() || std::holds_alternative<DialogueLine>(pSection->back()))
				pSection->push_back(DialogueChoices{});

			const auto pChoices{ std::get_if<DialogueChoices>(&pSection->back()) };
			if (!pChoices || pSection->size() < 2)
				throw std::runtime_error("A choice has to come right after a spoken line");

			pChoices->push_back(ParseChoice(line));
		}
		catch (const std::runtime_error& error)
		{
			throw std::runtime_error(location + ": " + error.what());
		}
	}
}

const DialogueSection& DialogueScript::GetSection(const std::string& name) const
{
	const auto it{ m_Sections.find(name) };
	if (it == m_Sections.end())
		throw std::runtime_error("The dialogue has no section called \"" + name + "\"");

	return it->second;
}

DialogueStep DialogueScript::ParseStep(const std::string& line, const std::string& location)
{
	if (line.starts_with(g_Arrow))
		return ParseJump(line.substr(g_Arrow.size()));

	if (line.starts_with('@'))
	{
		DialogueCommand command{ ParseCommand(line) };
		command.Location = location;
		return command;
	}

	DialogueLine spokenLine{ ParseLine(line) };
	spokenLine.Location = location;
	return spokenLine;
}

DialogueChoice DialogueScript::ParseChoice(const std::string& line)
{
	const size_t arrow{ line.rfind(g_Arrow) };
	const size_t end{ arrow == std::string::npos ? line.rfind(g_Lock) : arrow };
	if (end == std::string::npos)
		throw std::runtime_error("A choice needs -> and the section it leads to");

	std::string text{ Trim(line.substr(1, end - 1)) };
	const std::string mark{ TakeBrackets(text, '[', ']') };
	if (text.find_first_of("{}") != std::string::npos)
		throw std::runtime_error("The text of a choice can't have {tags}");

	const DialogueJump jump{ ParseJump(line.substr(end + g_Arrow.size())) };
	const bool isLocked{ arrow == std::string::npos };
	if (jump.Section.empty() != isLocked)
		throw std::runtime_error("A choice leads to a section after ->, or to nothing after -x");

	return { mark, text, jump.Section, jump.Condition };
}

DialogueCommand DialogueScript::ParseCommand(const std::string& line)
{
	DialogueCommand command{};

	// The word if can also be part of an argument with quotes
	const size_t lastQuote{ line.rfind('"') };
	const size_t end{ line.find(g_If, lastQuote == std::string::npos ? 0 : lastQuote) };
	if (end != std::string::npos)
		command.Condition = DialogueMemory::ParseCondition(line.substr(end + g_If.size()));

	std::istringstream words{ line.substr(1, end == std::string::npos ? end : end - 1) };
	words >> command.Name;

	std::string argument{};
	while (words >> std::quoted(argument))
	{
		command.Arguments.push_back(argument);
	}
	return command;
}

DialogueLine DialogueScript::ParseLine(const std::string& line)
{
	const size_t colon{ line.find(':') };
	if (colon == std::string::npos)
		throw std::runtime_error("Expected a line such as NAME: text");

	const size_t bracket{ line.find('(') };
	const size_t nameEnd{ std::min(bracket, colon) };
	std::string brackets{ Trim(line.substr(nameEnd, colon - nameEnd)) };
	const std::string expression{ TakeBrackets(brackets, '(', ')') };
	if (!brackets.empty())
		throw std::runtime_error("Expected an expression such as NAME (happy): text");

	return { Trim(line.substr(0, nameEnd)), expression, Trim(line.substr(colon + 1)) };
}

void DialogueScript::CheckSectionsExist() const
{
	for (const auto& [name, section] : m_Sections)
	{
		for (const DialogueStep& step : section)
		{
			if (const auto pJump{ std::get_if<DialogueJump>(&step) })
				GetSection(pJump->Section);

			if (const auto pChoices{ std::get_if<DialogueChoices>(&step) })
			{
				for (const DialogueChoice& choice : *pChoices)
				{
					if (!choice.IsLocked())
						GetSection(choice.Section);
				}
			}
		}
	}
}
