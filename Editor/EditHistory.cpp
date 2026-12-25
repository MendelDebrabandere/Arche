#include "Editor/EditHistory.h"

#include <utility>

using namespace tyche;

void EditHistory::Do(std::unique_ptr<EditCommand> pCommand)
{
	pCommand->Do();

	// Something new after an undo replaces what could be redone
	m_pCommands.resize(m_Count);

	if (m_IsStepOpen && m_pCommands.back()->Merge(*pCommand)) return;

	m_pCommands.push_back(std::move(pCommand));
	++m_Count;
	m_IsStepOpen = true;
}

void EditHistory::EndStep()
{
	if (m_IsStepOpen && m_pCommands.back()->ChangesNothing())
	{
		m_pCommands.back()->Undo();
		m_pCommands.pop_back();
		--m_Count;
	}
	m_IsStepOpen = false;
}

void EditHistory::Undo()
{
	EndStep();
	if (m_Count == 0) return;

	m_pCommands[m_Count - 1]->Undo();
	--m_Count;
}

void EditHistory::Redo()
{
	EndStep();
	if (m_Count == m_pCommands.size()) return;

	m_pCommands[m_Count]->Do();
	++m_Count;
}

void EditHistory::Clear()
{
	m_pCommands.clear();
	m_Count = 0;
	m_IsStepOpen = false;
}
