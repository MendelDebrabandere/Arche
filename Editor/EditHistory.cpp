#include "Editor/EditHistory.h"

#include <algorithm>

using namespace arche;

EditHistory::EditHistory(const std::function<void(const PropertyPath&, const std::string&)>& apply)
	: m_Apply{ apply }
{
}

void EditHistory::Change(const PropertyPath& path, const std::string& before, const std::string& after)
{
	if (before == after) return;

	m_Apply(path, after); // First, because a wrong value throws an error and is no step
	m_Values.try_emplace(path, before, before).first->second.Current = after;

	// Something new after an undo replaces what could be redone
	m_Steps.resize(m_Count);

	if (m_IsStepOpen && m_Steps.back().Path == path)
	{
		m_Steps.back().After = after;
	}
	else
	{
		m_Steps.push_back({ path, before, after });
		++m_Count;
		m_IsStepOpen = true;
	}
}

void EditHistory::EndStep()
{
	// Dragged back to where it was
	if (m_IsStepOpen && m_Steps.back().Before == m_Steps.back().After)
	{
		m_Steps.pop_back();
		--m_Count;
	}
	m_IsStepOpen = false;
}

void EditHistory::Undo()
{
	EndStep();
	if (!CanUndo()) return;

	--m_Count;
	Set(m_Steps[m_Count].Path, m_Steps[m_Count].Before);
}

void EditHistory::Redo()
{
	EndStep();
	if (!CanRedo()) return;

	Set(m_Steps[m_Count].Path, m_Steps[m_Count].After);
	++m_Count;
}

void EditHistory::Set(const PropertyPath& path, const std::string& value)
{
	m_Apply(path, value);
	m_Values.at(path).Current = value;
}

bool EditHistory::HasUnsavedChanges() const
{
	return std::ranges::any_of(m_Values, [](const auto& pair) { return pair.second.Current != pair.second.Saved; });
}

void EditHistory::MarkSaved()
{
	for (auto& [path, value] : m_Values)
		value.Saved = value.Current;
}

void EditHistory::Reapply(const std::filesystem::path& file) const
{
	for (const auto& [path, value] : m_Values)
	{
		if (path.Object.File == file && value.Current != value.Saved)
			m_Apply(path, value.Current);
	}
}
