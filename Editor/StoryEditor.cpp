#include "Editor/StoryEditor.h"

#include <algorithm>
#include <functional>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <utility>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Text/StyledText.h"

using namespace tyche;

namespace
{
	// Puts other lines in the place of some lines in a file
	class ReplaceLinesCommand final : public EditCommand
	{
	public:
		ReplaceLinesCommand(DialogueText& text, const std::string& file, size_t start, std::vector<std::string> before, std::vector<std::string> after)
			: m_Text{ text }, m_File{ file }, m_Start{ start }, m_Before{ std::move(before) }, m_After{ std::move(after) }
		{
		}

		void Do() override { m_Text.Replace(m_Start, m_Before.size(), m_After); }
		void Undo() override { m_Text.Replace(m_Start, m_After.size(), m_Before); }

		// Typing in one line is one step
		bool Merge(const EditCommand& next) override
		{
			const auto pNext{ dynamic_cast<const ReplaceLinesCommand*>(&next) };
			const bool isSameLine{ pNext && &pNext->m_Text == &m_Text && pNext->m_Start == m_Start
				&& m_Before.size() == 1 && m_After.size() == 1 && pNext->m_After.size() == 1 && pNext->m_Before.size() == 1 };
			if (isSameLine)
				m_After = pNext->m_After;
			return isSameLine;
		}

		bool ChangesNothing() const override { return m_Before == m_After; }
		const std::filesystem::path& GetFile() const override { return m_File; }
		size_t GetStart() const { return m_Start; }

	private:
		DialogueText& m_Text;
		std::filesystem::path m_File{};
		size_t m_Start{};
		std::vector<std::string> m_Before{};
		std::vector<std::string> m_After{};
	};

	template <typename Range, typename T, typename Projection = std::identity>
	bool Contains(const Range& range, const T& value, Projection projection = {})
	{
		return std::ranges::find(range, value, projection) != std::ranges::end(range);
	}

	bool CanWrite(const DialogueText::Line& line)
	{
		return std::holds_alternative<DialogueLine>(line.Meaning) || std::holds_alternative<DialogueChoice>(line.Meaning);
	}
}

StoryEditor::StoryEditor(StorySettings settings)
	: m_Settings{ std::move(settings) }
{
	m_Settings.AddCast(m_Cast);
	for (const StorySettings::Part& part : m_Settings.Parts)
	{
		for (const std::string& file : part.Files)
			m_Texts.emplace(file, ResourceManager::GetInstance().GetFullPath(file));
	}
	if (m_Texts.empty())
		throw std::runtime_error("The story has no files");
	OpenFile(m_Settings.Parts.front().Files.at(0));
}

void StoryEditor::Open(const std::string& section)
{
	const std::string file{ FindFile(section) };
	if (file.empty()) return;

	EndStep();
	m_File = file;
	m_Section = section;
	m_Selected.reset();
}

void StoryEditor::OpenFile(const std::string& file)
{
	EndStep();
	const std::vector<Section>& sections{ m_Texts.at(file).GetSections() };
	m_File = file;
	m_Section = sections.empty() ? "" : sections.front().Name;
	m_Selected.reset();
}

const StoryEditor::Section* StoryEditor::FindSection(const std::string& file, const std::string& section) const
{
	const std::vector<Section>& sections{ m_Texts.at(file).GetSections() };
	const auto it{ std::ranges::find(sections, section, &Section::Name) };
	return it == sections.end() ? nullptr : &*it;
}

std::string StoryEditor::FindFile(const std::string& section) const
{
	const auto it{ std::ranges::find_if(m_Texts, [this, &section](const auto& pair) { return FindSection(pair.first, section) != nullptr; }) };
	return it == m_Texts.end() ? "" : it->first;
}

std::vector<StoryEditor::Link> StoryEditor::GetLinks(const std::string& file, const Section& section) const
{
	std::vector<Link> links{};
	const std::vector<Line>& lines{ m_Texts.at(file).GetLines() };
	for (size_t i{ section.Start }; i < section.End; ++i)
	{
		if (const auto pJump{ std::get_if<DialogueJump>(&lines[i].Meaning) })
			links.push_back({ i, pJump->Section });
		else if (const auto pChoice{ std::get_if<DialogueChoice>(&lines[i].Meaning) }; pChoice && !pChoice->IsLocked())
			links.push_back({ i, pChoice->Section });
		else if (const auto pCommand{ std::get_if<DialogueCommand>(&lines[i].Meaning) })
		{
			if (Contains(m_Settings.LinkCommands, pCommand->Name) && !pCommand->Arguments.empty())
				links.push_back({ i, pCommand->Arguments.back() });
		}
	}
	return links;
}

std::vector<std::string> StoryEditor::GetOrigins(const std::string& section) const
{
	std::vector<std::string> origins{};
	for (const auto& [file, text] : m_Texts)
	{
		for (const Section& other : text.GetSections())
		{
			if (Contains(GetLinks(file, other), section, &Link::Section))
				origins.push_back(other.Name);
		}
	}
	return origins;
}

void StoryEditor::Select(std::optional<size_t> line)
{
	EndStep();
	m_Selected = line;
}

void StoryEditor::SelectNext(int direction)
{
	const Section* pSection{ GetSection() };
	if (!m_Selected || !pSection) return;

	const std::vector<Line>& lines{ GetText().GetLines() };
	const auto start{ static_cast<std::ptrdiff_t>(pSection->Start) };
	const auto end{ static_cast<std::ptrdiff_t>(pSection->End) };
	for (std::ptrdiff_t i{ static_cast<std::ptrdiff_t>(*m_Selected) + direction }; i > start && i < end; i += direction)
	{
		if (CanWrite(lines[static_cast<size_t>(i)]))
			return Select(static_cast<size_t>(i));
	}
}

void StoryEditor::Replace(size_t start, size_t count, const std::vector<std::string>& texts)
{
	const auto lines{ GetText().GetLines() | std::views::drop(start) | std::views::take(count) };
	std::vector<std::string> before{};
	std::ranges::transform(lines, std::back_inserter(before), &Line::Text);

	m_History.Do(std::make_unique<ReplaceLinesCommand>(m_Texts.at(m_File), m_File, start, before, texts));
	++m_Revision;
}

void StoryEditor::Change(const std::string& text)
{
	if (m_Selected && GetText().GetLines()[*m_Selected].Text != text)
		Replace(*m_Selected, 1, { text });
}

void StoryEditor::Split(size_t position)
{
	const auto pLine{ m_Selected ? std::get_if<DialogueLine>(&GetText().GetLines()[*m_Selected].Meaning) : nullptr };
	if (!pLine) return;

	DialogueLine first{ *pLine };
	DialogueLine second{ *pLine };
	second.Expression.clear(); // It keeps the face
	first.Text = pLine->Text.substr(0, position);
	second.Text = position < pLine->Text.size() ? pLine->Text.substr(position) : "";

	EndStep();
	Replace(*m_Selected, 1, { DialogueText::WriteLine(first), DialogueText::WriteLine(second) });
	Select(*m_Selected + 1);
}

bool StoryEditor::CanDelete() const
{
	// The choices belong to the line before them, so that one has to stay
	const std::vector<Line>& lines{ GetText().GetLines() };
	if (!m_Selected || !std::holds_alternative<DialogueLine>(lines[*m_Selected].Meaning)) return false;

	const auto itNext{ std::find_if(lines.begin() + static_cast<std::ptrdiff_t>(*m_Selected) + 1, lines.end(),
		[](const Line& line) { return !std::holds_alternative<std::monostate>(line.Meaning); }) };
	return itNext == lines.end() || !std::holds_alternative<DialogueChoice>(itNext->Meaning);
}

void StoryEditor::Delete()
{
	if (!CanDelete()) return;

	const size_t deleted{ *m_Selected };
	SelectNext(-1);
	EndStep();
	Replace(deleted, 1, {});
	if (m_Selected == deleted)
		m_Selected.reset();
}

void StoryEditor::Undo()
{
	EndStep();
	if (const EditCommand* pCommand{ m_History.GetNextUndo() })
	{
		m_History.Undo();
		ShowChange(*pCommand);
	}
}

void StoryEditor::Redo()
{
	EndStep();
	if (const EditCommand* pCommand{ m_History.GetNextRedo() })
	{
		m_History.Redo();
		ShowChange(*pCommand);
	}
}

// Goes to where it happened, because that can be in another file
void StoryEditor::ShowChange(const EditCommand& command)
{
	++m_Revision;
	const size_t line{ static_cast<const ReplaceLinesCommand&>(command).GetStart() };
	m_File = command.GetFile().generic_string();
	for (const Section& section : GetText().GetSections())
	{
		if (line >= section.Start && line < section.End)
			m_Section = section.Name;
	}

	const std::vector<Line>& lines{ GetText().GetLines() };
	m_Selected.reset();
	if (line < lines.size() && CanWrite(lines[line]))
		m_Selected = line;
}

std::string StoryEditor::FindMistake(const Line& line) const
{
	if (!line.Mistake.empty()) return line.Mistake;

	const auto pLine{ std::get_if<DialogueLine>(&line.Meaning) };
	return pLine ? FindTextMistake(*pLine) : "";
}

std::string StoryEditor::FindTextMistake(const DialogueLine& line) const
{
	const auto itSpeaker{ m_Cast.GetSpeakers().find(line.Speaker) };
	if (itSpeaker == m_Cast.GetSpeakers().end()) return "There is no speaker called " + line.Speaker;

	const DialoguePortrait* pPortrait{ itSpeaker->second.pPortrait.get() };
	if (!line.Expression.empty() && (!pPortrait || !Contains(pPortrait->Expressions, line.Expression)))
		return line.Speaker + " has no face called " + line.Expression;
	if (line.Text.empty()) return "There is nothing here yet";

	// The fonts of the engine only have these
	const bool isPlain{ std::ranges::all_of(line.Text, [](char letter) { return letter >= ' ' && letter <= '~'; }) };
	if (!isPlain) return "The font of the game doesn't have all of these letters";

	try
	{
		ParseStyledText(line.Text, m_Cast.GetTextStyles());
		return {};
	}
	catch (const std::exception& error)
	{
		return error.what();
	}
}

bool StoryEditor::HasUnsavedChanges() const
{
	return std::ranges::any_of(m_Texts | std::views::values, &DialogueText::HasChanges);
}

void StoryEditor::Save()
{
	EndStep();
	for (DialogueText& text : m_Texts | std::views::values)
		text.Save();
}

void StoryEditor::Reload(const std::string& file)
{
	const auto it{ m_Texts.find(file) };
	if (it == m_Texts.end() || !it->second.Reload()) return;

	// The steps know their lines by number, and those can be other lines now
	m_History.Clear();
	m_Selected.reset();
	++m_Revision;
}

void StoryEditor::PlayFrom(size_t line)
{
	const Section* pSection{ GetSection() };
	if (!pSection) return;

	StoryPosition position{ pSection->Name };
	bool wasChoice{};
	for (size_t i{ pSection->Start + 1 }; i < line; ++i)
	{
		const DialogueText::Content& meaning{ GetText().GetLines()[i].Meaning };
		if (std::holds_alternative<std::monostate>(meaning)) continue;

		// All the choices of a line are one step
		const bool isChoice{ std::holds_alternative<DialogueChoice>(meaning) };
		if (!isChoice || !wasChoice)
			++position.Step;
		wasChoice = isChoice;
	}

	// Choices show up together with the line before them
	if (line < pSection->End && position.Step > 0 && std::holds_alternative<DialogueChoice>(GetText().GetLines()[line].Meaning))
		position.Step -= wasChoice ? 2 : 1;
	m_PlayRequest = position;
}

std::optional<StoryPosition> StoryEditor::TakePlayRequest()
{
	return std::exchange(m_PlayRequest, std::nullopt);
}
