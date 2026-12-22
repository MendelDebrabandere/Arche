#include "Arche/Dialogue/DialogueComponent.h"

#include <algorithm>
#include <iterator>
#include <ranges>
#include <stdexcept>

using namespace arche;

void DialogueComponent::SetScript(DialogueScript script)
{
	// What is playing now points into the old script
	m_Interrupted = {};
	GoTo({});

	m_Script = std::move(script);
	CheckScript();
}

void DialogueComponent::Start(const std::string& section)
{
	m_Interrupted = {};
	GoTo({ &m_Script.GetSection(section) });
}

void DialogueComponent::Interrupt(const std::string& section)
{
	// Go back to the step that is playing, unless the section still has to begin
	if (m_Next.pSection)
		m_Interrupted = { m_Next.pSection, std::max<size_t>(m_Next.Step, 1) - 1 };

	GoTo({ &m_Script.GetSection(section) });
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

void DialogueComponent::Choose(size_t choiceIndex)
{
	if (!m_Choices.empty())
		GoTo({ &m_Script.GetSection(m_Choices.at(choiceIndex).Section) });
}

void DialogueComponent::CheckScript() const
{
	for (const auto& section : m_Script.GetSections() | std::views::values)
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
