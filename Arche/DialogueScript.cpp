#include "DialogueScript.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace arche;

namespace
{
	const std::string g_Arrow{ "->" };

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
}

DialogueScript::DialogueScript(const std::string& fullPath)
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

		try
		{
			if (line.starts_with('#'))
			{
				pSection = &m_Sections[Trim(line.substr(1))];
				continue;
			}

			if (!pSection)
				throw std::runtime_error("The file has to start with a # section");

			if (!line.starts_with('?'))
			{
				pSection->push_back(ParseStep(line));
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
			throw std::runtime_error(fullPath + ", line " + std::to_string(lineNumber) + ": " + error.what());
		}
	}

	CheckSectionsExist();
}

const DialogueSection& DialogueScript::GetSection(const std::string& name) const
{
	const auto it{ m_Sections.find(name) };
	if (it == m_Sections.end())
		throw std::runtime_error("The dialogue has no section called \"" + name + "\"");

	return it->second;
}

DialogueStep DialogueScript::ParseStep(const std::string& line)
{
	if (line.starts_with(g_Arrow))
		return DialogueJump{ Trim(line.substr(g_Arrow.size())) };

	if (line.starts_with('@'))
		return ParseCommand(line);

	return ParseLine(line);
}

DialogueChoice DialogueScript::ParseChoice(const std::string& line)
{
	const size_t arrow{ line.rfind(g_Arrow) };
	if (arrow == std::string::npos)
		throw std::runtime_error("A choice needs -> and the section it leads to");

	std::string text{ Trim(line.substr(1, arrow - 1)) };
	const std::string mark{ TakeBrackets(text, '[', ']') };
	return { mark, text, Trim(line.substr(arrow + g_Arrow.size())) };
}

DialogueCommand DialogueScript::ParseCommand(const std::string& line)
{
	std::istringstream words{ line.substr(1) };
	DialogueCommand command{};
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
	std::string expression{ Trim(line.substr(nameEnd, colon - nameEnd)) };

	return { Trim(line.substr(0, nameEnd)), TakeBrackets(expression, '(', ')'), Trim(line.substr(colon + 1)) };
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
					GetSection(choice.Section);
			}
		}
	}
}
