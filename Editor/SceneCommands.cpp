#include "Editor/SceneCommands.h"

using namespace tyche;

ChangeValueCommand::ChangeValueCommand(SceneText& text, const PropertyPath& path, const std::string& before, const std::string& after, const Apply& apply)
	: m_Text{ text }
	, m_Path{ path }
	, m_Before{ before }
	, m_After{ after }
	, m_Apply{ apply }
{
}

void ChangeValueCommand::Do()
{
	m_Apply(m_Path, m_After); // First, because a value that isn't allowed throws an error
	m_TextBefore = m_Text.SetValue(m_Path, m_After);
}

void ChangeValueCommand::Undo()
{
	m_Apply(m_Path, m_Before);
	m_Text.SetValue(m_Path, m_TextBefore);
}

bool ChangeValueCommand::Merge(const EditCommand& next)
{
	const auto pNext{ dynamic_cast<const ChangeValueCommand*>(&next) };
	if (!pNext || pNext->m_Path != m_Path) return false;

	m_After = pNext->m_After;
	return true;
}

AddObjectCommand::AddObjectCommand(SceneText& text, const std::filesystem::path& file, const SceneText::Block& block, Kind kind, const std::function<void()>& reopen)
	: m_Text{ text }
	, m_File{ file }
	, m_Block{ block }
	, m_Kind{ kind }
	, m_Reopen{ reopen }
{
}

void AddObjectCommand::Change(bool isAdding)
{
	if (isAdding)
		m_Text.Insert(m_Block);
	else
		m_Text.Remove(m_Block);
	m_Reopen();
}
