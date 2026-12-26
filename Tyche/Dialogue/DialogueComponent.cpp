#include "Tyche/Dialogue/DialogueComponent.h"

#include <algorithm>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <variant>

using namespace tyche;

namespace
{
	bool IsSameStep(const DialogueStep& step, const DialogueStep& other)
	{
		const auto pLine{ std::get_if<DialogueLine>(&step) };
		const auto pOtherLine{ std::get_if<DialogueLine>(&other) };
		if (pLine && pOtherLine)
			return pLine->Speaker == pOtherLine->Speaker && pLine->Text == pOtherLine->Text;

		const auto pCommand{ std::get_if<DialogueCommand>(&step) };
		const auto pOtherCommand{ std::get_if<DialogueCommand>(&other) };
		return pCommand && pOtherCommand && pCommand->Name == pOtherCommand->Name && pCommand->Arguments == pOtherCommand->Arguments;
	}
}

void DialogueComponent::SetScript(DialogueScript script)
{
	// What is playing now points into the old script
	m_Interrupted = {};
	GoTo({});

	CheckScript(script);
	m_Script = std::move(script);
}

void DialogueComponent::ReplaceScript(DialogueScript script)
{
	CheckScript(script);

	// The next step comes after the one that is playing now, unless that is a line, because its text can be another one now
	const size_t current{ std::max<size_t>(m_Next.Step, 1) - 1 };
	Bookmark next{ FindAgain({ m_Next.pSection, current }, script) };
	if (!m_pLine && m_Next.Step > 0 && next.pSection)
		next.Step = std::min(next.Step + 1, next.pSection->size());
	const Bookmark interrupted{ FindAgain(m_Interrupted, script) };

	m_pLine = nullptr;
	m_Choices.clear();
	m_Next = next;
	m_Interrupted = interrupted;
	m_Script = std::move(script); // The sections themselves don't move, so the bookmarks stay right
}

DialogueComponent::Bookmark DialogueComponent::FindAgain(const Bookmark& bookmark, const DialogueScript& script) const
{
	if (!bookmark.pSection) return {};

	const auto& sections{ m_Script.GetSections() };
	const auto itSection{ std::ranges::find_if(sections, [&bookmark](const auto& pair) { return &pair.second == bookmark.pSection; }) };
	const DialogueSection& section{ script.GetSection(itSection->first) };

	// Something new before it can have moved it. If it was changed itself, it is still at the same place.
	const auto getDistance = [&bookmark](size_t step) { return step > bookmark.Step ? step - bookmark.Step : bookmark.Step - step; };
	size_t best{ section.size() };
	for (size_t i{}; i < section.size(); ++i)
	{
		const bool isSame{ bookmark.Step < bookmark.pSection->size() && IsSameStep(section[i], (*bookmark.pSection)[bookmark.Step]) };
		if (isSame && (best == section.size() || getDistance(i) < getDistance(best)))
			best = i;
	}
	return { &section, best == section.size() ? std::min(bookmark.Step, best) : best };
}

void DialogueComponent::Start(const std::string& section, size_t step)
{
	m_Interrupted = {};
	GoTo({ &m_Script.GetSection(section), step });
}

void DialogueComponent::Interrupt(const std::string& section)
{
	// Go back to the step that is playing, unless the section still has to begin
	if (m_Next.pSection)
		m_Interrupted = { m_Next.pSection, std::max<size_t>(m_Next.Step, 1) - 1 };

	GoTo({ &m_Script.GetSection(section) });
}

std::string DialogueComponent::FollowJumps(std::string section) const
{
	while (true)
	{
		const DialogueSection& steps{ m_Script.GetSection(section) };
		const auto itStep{ std::ranges::find_if(steps, [this](const DialogueStep& step)
			{
				const auto pJump{ std::get_if<DialogueJump>(&step) };
				return !pJump || m_Memory.Holds(pJump->Condition);
			}) };

		const auto pJump{ itStep != steps.end() ? std::get_if<DialogueJump>(&*itStep) : nullptr };
		if (!pJump) return section;
		section = pJump->Section;
	}
}

void DialogueComponent::GoTo(const Bookmark& bookmark)
{
	m_Next = bookmark;
	m_IsCommandDone = nullptr;
	m_pLine = nullptr;
	m_Choices.clear();
}

void DialogueComponent::Update()
{
	// Go on until there is something to wait for
	while (m_Next.pSection && !m_pLine)
	{
		if (m_IsCommandDone && !m_IsCommandDone()) return;
		m_IsCommandDone = nullptr;

		if (m_Next.Step == m_Next.pSection->size())
		{
			GoTo(m_Interrupted);
			m_Interrupted = {};
			continue;
		}

		const DialogueStep& step{ (*m_Next.pSection)[m_Next.Step] };
		++m_Next.Step;
		std::visit([this](const auto& content) { Execute(content); }, step);
	}
}

void DialogueComponent::Continue()
{
	if (m_Choices.empty())
		m_pLine = nullptr;
}

void DialogueComponent::Choose(size_t choiceIndex, const std::string& speaker)
{
	if (m_Choices.empty()) return;

	const DialogueChoice choice{ m_Choices.at(choiceIndex) };
	if (choice.IsLocked()) return;

	Record(speaker, choice.Text, true);
	GoTo({ &m_Script.GetSection(choice.Section) });
}

void DialogueComponent::SetStranger(const std::string& speaker, const std::string& fact, const std::string& description)
{
	if (!m_Speakers.contains(speaker))
		throw std::runtime_error("There is no speaker called " + speaker);

	m_Strangers[speaker] = { fact, description };
}

const std::string& DialogueComponent::GetName(const std::string& speaker) const
{
	const auto it{ m_Strangers.find(speaker) };
	const bool isStranger{ it != m_Strangers.end() && !m_Memory.Has(it->second.Fact) };
	return isStranger ? it->second.Description : GetSpeaker(speaker).Name;
}

void DialogueComponent::Record(const std::string& speaker, const std::string& text, bool isAnswer)
{
	const DialogueRecord record{ speaker, speaker.empty() ? "" : GetName(speaker), text, isAnswer };

	// A line that starts again after an interruption is only there once
	const bool isRepeated{ !m_History.empty() && m_History.back().Speaker == speaker && m_History.back().Text == text };
	if (isRepeated) return;

	constexpr size_t maxCount{ 200 };
	m_History.push_back(record);
	if (m_History.size() > maxCount)
		m_History.pop_front();
}

void DialogueComponent::CheckScript(const DialogueScript& script) const
{
	for (const auto& section : script.GetSections() | std::views::values)
	{
		for (const DialogueStep& step : section)
		{
			if (const auto pLine{ std::get_if<DialogueLine>(&step) })
				CheckLine(*pLine);

			const auto pCommand{ std::get_if<DialogueCommand>(&step) };
			if (pCommand && !m_Commands.contains(pCommand->Name))
				throw std::runtime_error(pCommand->Location + ": There is no command called @" + pCommand->Name);
		}
	}
}

void DialogueComponent::CheckLine(const DialogueLine& line) const
{
	if (!m_Speakers.contains(line.Speaker))
		throw std::runtime_error(line.Location + ": There is no speaker called " + line.Speaker);

	try
	{
		ParseStyledText(line.Text, m_TextStyles);
	}
	catch (const std::exception& error)
	{
		throw std::runtime_error(line.Location + ": " + error.what());
	}
}

void DialogueComponent::Execute(const DialogueLine& line)
{
	m_pLine = &line;

	std::string text{};
	for (const StyledLetter& letter : ParseStyledText(line.Text, m_TextStyles))
	{
		text += letter.Character;
	}
	Record(line.Speaker, text, false);

	// Choices show up together with the line before them
	if (m_Next.Step == m_Next.pSection->size()) return;
	const auto pChoices{ std::get_if<DialogueChoices>(&(*m_Next.pSection)[m_Next.Step]) };
	if (!pChoices) return;

	std::ranges::copy_if(*pChoices, std::back_inserter(m_Choices),
		[this](const DialogueChoice& choice) { return m_Memory.Holds(choice.Condition); });
}

void DialogueComponent::Execute(const DialogueChoices&)
{
	// Already handled by the line before them
}

void DialogueComponent::Execute(const DialogueCommand& command)
{
	if (!m_Memory.Holds(command.Condition)) return;

	// Keep the condition apart until the handler is done, because the handler can start another section
	const DialogueSection* pSection{ m_Next.pSection };
	Condition isDone{};
	try
	{
		isDone = m_Commands.at(command.Name)(command.Arguments);
	}
	catch (const std::exception& error)
	{
		throw std::runtime_error(command.Location + ": @" + command.Name + ": " + error.what());
	}
	if (m_Next.pSection == pSection)
		m_IsCommandDone = std::move(isDone);
}

void DialogueComponent::Execute(const DialogueJump& jump)
{
	if (m_Memory.Holds(jump.Condition))
		GoTo({ &m_Script.GetSection(jump.Section) });
}
