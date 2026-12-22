#include "DialogueComponent.h"

#include <stdexcept>

using namespace arche;

void DialogueComponent::SetScript(DialogueScript script)
{
	m_Script = std::move(script);
	CheckScript();
}

void DialogueComponent::Start(const std::string& section)
{
	m_pSection = &m_Script.GetSection(section);
	m_NextStep = 0;
	m_IsCommandDone = nullptr;
	m_pLine = nullptr;
	m_pChoices = nullptr;
}

void DialogueComponent::Update()
{
	// Go on until there is something to wait for
	while (m_pSection && !m_pLine)
	{
		if (m_IsCommandDone && !m_IsCommandDone()) return;
		m_IsCommandDone = nullptr;

		if (m_NextStep == m_pSection->size())
		{
			m_pSection = nullptr;
			return;
		}

		const DialogueStep& step{ (*m_pSection)[m_NextStep] };
		++m_NextStep;
		std::visit([this](const auto& content) { Execute(content); }, step);
	}
}

void DialogueComponent::Continue()
{
	if (!m_pChoices)
		m_pLine = nullptr;
}

void DialogueComponent::Choose(size_t choiceIndex)
{
	if (m_pChoices)
		Start(m_pChoices->at(choiceIndex).Section);
}

void DialogueComponent::CheckScript() const
{
	for (const auto& [name, section] : m_Script.GetSections())
	{
		for (const DialogueStep& step : section)
		{
			const auto pLine{ std::get_if<DialogueLine>(&step) };
			if (pLine && !m_Speakers.contains(pLine->Speaker))
				throw std::runtime_error("Unknown speaker in the dialogue section \"" + name + "\": " + pLine->Speaker);

			const auto pCommand{ std::get_if<DialogueCommand>(&step) };
			if (pCommand && !m_Commands.contains(pCommand->Name))
				throw std::runtime_error("Unknown command in the dialogue section \"" + name + "\": @" + pCommand->Name);
		}
	}
}

void DialogueComponent::Execute(const DialogueLine& line)
{
	m_pLine = &line;

	// Choices show up together with the line before them
	if (m_NextStep == m_pSection->size()) return;
	m_pChoices = std::get_if<DialogueChoices>(&(*m_pSection)[m_NextStep]);
}

void DialogueComponent::Execute(const DialogueChoices&)
{
	// Already handled by the line before them
}

void DialogueComponent::Execute(const DialogueCommand& command)
{
	// Keep the condition apart until the handler is done, because the handler can start another section
	const DialogueSection* pSection{ m_pSection };
	Condition isDone{ m_Commands.at(command.Name)(command.Arguments) };
	if (m_pSection == pSection)
		m_IsCommandDone = std::move(isDone);
}

void DialogueComponent::Execute(const DialogueJump& jump)
{
	Start(jump.Section);
}
