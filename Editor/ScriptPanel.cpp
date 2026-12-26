#include "Editor/ScriptPanel.h"

#include <algorithm>
#include <map>
#include <variant>
#include <imgui.h>
#include <imgui_internal.h> // To change a text while someone is typing in it

#include "Tyche/Rendering/Texture2D.h"
#include "Editor/DocumentTabs.h"
#include "Editor/IconButton.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/Labels.h"
#include "Editor/StyledTextView.h"

using namespace tyche;

namespace
{
	constexpr ImVec4 g_Red{ 1.f, 0.4f, 0.35f, 1.f };
	constexpr ImVec4 g_LinkColor{ 0.4f, 0.7f, 1.f, 1.f };

	float GetFaceSize() { return ImGui::GetFontSize() * 2.6f; }
	float GetLargeFaceSize() { return ImGui::GetFontSize() * 5.5f; }

	// The head of someone, with this expression. An unknown one is their first face.
	void DrawFace(const DialogueSpeaker& speaker, const std::string& expression, const glm::vec2& position, float size)
	{
		if (!speaker.pPortrait) return;
		const DialoguePortrait& portrait{ *speaker.pPortrait };

		// A square around the face, or around the top of a portrait that is only one picture
		glm::ivec2 corner{ portrait.FacePosition };
		glm::ivec2 faceSize{};
		if (portrait.pFaces)
			faceSize = portrait.GetFaceSize();
		else
		{
			const int width{ static_cast<int>(portrait.pBody->GetSize().x) };
			corner = { width / 4, 0 };
			faceSize = { width / 2, width / 2 };
		}
		const float scale{ size / static_cast<float>(std::max(faceSize.x, faceSize.y)) };
		const glm::vec2 pictureSize{ glm::vec2{ faceSize } * scale };
		if (portrait.pBody)
			ImGuiLayer::ShowPixelArt(portrait.pBody->GetSDLTexture(), { corner.x, corner.y, faceSize.x, faceSize.y }, position, pictureSize);
		if (portrait.pFaces)
		{
			const auto it{ std::ranges::find(portrait.Expressions, expression) };
			const int row{ it == portrait.Expressions.end() ? 0 : static_cast<int>(it - portrait.Expressions.begin()) };
			ImGuiLayer::ShowPixelArt(portrait.pFaces->GetSDLTexture(), { 0, row * faceSize.y, faceSize.x, faceSize.y }, position, pictureSize);
		}
	}

	const DialogueSpeaker* FindSpeaker(const StoryEditor& story, const std::string& name)
	{
		const auto& speakers{ story.GetCast().GetSpeakers() };
		const auto it{ speakers.find(name) };
		return it == speakers.end() ? nullptr : &it->second;
	}

	// The face from a line before this one, when it doesn't have its own
	std::string FindExpression(const StoryEditor& story, size_t index, const DialogueLine& line)
	{
		const auto& lines{ story.GetText().GetLines() };
		for (size_t i{ index + 1 }; i-- > story.GetSection()->Start;)
		{
			const auto pLine{ std::get_if<DialogueLine>(&lines[i].Meaning) };
			if (pLine && pLine->Speaker == line.Speaker && !pLine->Expression.empty()) return pLine->Expression;
		}
		return {};
	}

	// Everything from the " if " on
	std::string FindCondition(const std::string& text)
	{
		const size_t start{ text.rfind(" if ") };
		return start == std::string::npos ? "" : text.substr(start + 1);
	}

	bool ShowLink(const std::string& section)
	{
		ImGui::PushStyleColor(ImGuiCol_Text, g_LinkColor);
		const bool isClicked{ ImGui::SmallButton(GetLabel(section).c_str()) };
		ImGui::PopStyleColor();
		return isClicked;
	}

	struct WordsInput
	{
		std::string& Text;
		TextRange& Range;
		std::optional<TextRange>& NextRange;
	};

	int UpdateWords(ImGuiInputTextCallbackData* pData)
	{
		auto& input{ *static_cast<WordsInput*>(pData->UserData) };
		if (pData->EventFlag == ImGuiInputTextFlags_CallbackResize)
		{
			input.Text.resize(static_cast<size_t>(pData->BufTextLen));
			pData->Buf = input.Text.data();
			return 0;
		}

		if (input.NextRange)
		{
			const int length{ pData->BufTextLen };
			pData->SelectionStart = std::min(static_cast<int>(input.NextRange->Start), length);
			pData->SelectionEnd = pData->CursorPos = std::min(static_cast<int>(input.NextRange->End), length);
			input.NextRange.reset();
		}
		const auto [start, end]{ std::minmax(pData->SelectionStart, pData->SelectionEnd) };
		input.Range = start == end ? TextRange{ static_cast<size_t>(pData->CursorPos), static_cast<size_t>(pData->CursorPos) }
			: TextRange{ static_cast<size_t>(start), static_cast<size_t>(end) };
		return 0;
	}
}

void ScriptPanel::Show(StoryEditor& story, DocumentTabs& documents)
{
	m_IsFocused = false;
	if (ImGui::Begin(Name))
	{
		m_IsFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
		Follow(story);

		if (const auto pSection{ story.GetSection() })
			ShowHeader(story, documents, *pSection);
		ImGui::Separator();

		// Another section starts at its top
		ImGui::BeginChild((m_File + m_Section).c_str());
		if (const auto pSection{ story.GetSection() })
		{
			// Writing can add and remove lines, and then the rest waits for the next frame
			const std::uint32_t revision{ story.GetRevision() };
			const std::string name{ pSection->Name };
			for (size_t i{ pSection->Start + 1 }; i < pSection->End; ++i)
			{
				ImGui::PushID(static_cast<int>(i));
				ShowRow(story, i);
				ImGui::PopID();
				if (story.GetRevision() != revision || story.GetSection()->Name != name) break;
			}
		}
		// Room to scroll the last line up
		ImGui::Dummy({ 0.f, ImGui::GetFontSize() * 8.f });
		ImGui::EndChild();
	}
	ImGui::End();
}

void ScriptPanel::Follow(const StoryEditor& story)
{
	const std::string section{ story.GetSection() ? story.GetSection()->Name : "" };
	const bool isSameLine{ m_File == story.GetFile() && m_Section == section && m_Line == story.GetSelected() };
	if (isSameLine && m_Revision == story.GetRevision()) return;

	m_File = story.GetFile();
	m_Section = section;
	m_Line = story.GetSelected();
	m_Revision = story.GetRevision();
	m_Words.clear();
	if (!m_Line) return;

	const DialogueText::Content& meaning{ story.GetText().GetLines()[*m_Line].Meaning };
	if (const auto pLine{ std::get_if<DialogueLine>(&meaning) })
		m_Words = pLine->Text;
	else if (const auto pChoice{ std::get_if<DialogueChoice>(&meaning) })
		m_Words = pChoice->Text;

	m_NextRange = isSameLine ? m_Range : TextRange{ m_Words.size(), m_Words.size() };
	m_IsTakingFocus = true;
	m_IsScrolling = !isSameLine;
}

void ScriptPanel::ShowHeader(StoryEditor& story, DocumentTabs& documents, const DialogueText::Section& section)
{
	if (ShowIconButton(Icon::Play, "Play from here (F5). It saves first."))
		story.PlayFrom(story.GetSelected().value_or(section.Start + 1));

	ImGui::SameLine();
	ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.3f);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(GetLabel(section.Name).c_str());
	ImGui::PopFont();
	ImGui::SetItemTooltip("# %s, in %s", section.Name.c_str(), story.GetFile().c_str());

	const char* pDirections{ "Stage directions" };
	const char* pOpen{ "Open file" };
	const float width{ ImGui::CalcTextSize(pDirections).x + ImGui::CalcTextSize(pOpen).x + ImGui::GetFrameHeight() * 3.f };
	ImGui::SameLine(std::max(ImGui::GetWindowWidth() - width, 0.f));
	ImGui::Checkbox(pDirections, &m_IsShowingDirections);
	ImGui::SetItemTooltip("What happens between the lines");
	ImGui::SameLine();
	if (ImGui::Button(pOpen))
	{
		story.Save(); // The tab reads it from the disk
		documents.Open(story.GetFile());
	}
	ImGui::SetItemTooltip("As text in a tab, to change anything else. It saves first.");

	ShowOrigins(story, section);
}

void ScriptPanel::ShowOrigins(StoryEditor& story, const DialogueText::Section& section)
{
	if (m_OriginsSection != section.Name || m_OriginsRevision != story.GetRevision() || m_Origins.empty())
	{
		m_Origins = story.GetOrigins(section.Name);
		m_OriginsSection = section.Name;
		m_OriginsRevision = story.GetRevision();
	}
	if (m_Origins.empty()) return;

	ImGui::TextDisabled("Comes after");
	std::string clicked{};
	for (const std::string& origin : m_Origins)
	{
		ImGui::SameLine();
		if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(GetLabel(origin).c_str()).x)
			ImGui::NewLine();
		if (ShowLink(origin))
			clicked = origin;
	}
	if (!clicked.empty())
		story.Open(clicked);
}

void ScriptPanel::ShowRow(StoryEditor& story, size_t index)
{
	const DialogueText::Line line{ story.GetText().GetLines()[index] }; // A copy, because writing replaces it
	const bool isSelected{ story.GetSelected() == index };

	if (const auto pLine{ std::get_if<DialogueLine>(&line.Meaning) })
	{
		if (isSelected)
			ShowLineEditor(story, index, *pLine);
		else
			ShowLine(story, index, *pLine);
		ShowMistake(story, line);
	}
	else if (const auto pChoice{ std::get_if<DialogueChoice>(&line.Meaning) })
		ShowChoice(story, index, *pChoice);
	else if (!line.Mistake.empty())
	{
		ImGui::TextWrapped("%s", line.Text.c_str());
		ShowMistake(story, line);
	}
	else
		ShowDirection(story, line);
}

void ScriptPanel::ShowMistake(const StoryEditor& story, const DialogueText::Line& line) const
{
	const std::string mistake{ story.FindMistake(line) };
	if (!mistake.empty())
		ImGui::TextColored(g_Red, "%s", mistake.c_str());
}

void ScriptPanel::ShowLine(StoryEditor& story, size_t index, const DialogueLine& line) const
{
	const float gap{ ImGui::GetStyle().ItemSpacing.x };
	const float left{ GetFaceSize() + gap * 2.f };
	const float width{ ImGui::GetContentRegionAvail().x };
	const float textWidth{ width - left - gap };
	const TextStyles& styles{ story.GetCast().GetTextStyles() };
	const float textHeight{ DrawStyledText(line.Text, styles, {}, textWidth, false) };

	const DialogueSpeaker* pSpeaker{ FindSpeaker(story, line.Speaker) };
	const bool hasFace{ pSpeaker && pSpeaker->pPortrait };
	const float nameHeight{ ImGui::GetTextLineHeightWithSpacing() };
	const float padding{ ImGui::GetStyle().FramePadding.y };
	const float height{ std::max(nameHeight + textHeight, hasFace ? GetFaceSize() : 0.f) + padding * 2.f };

	const ImVec2 corner{ ImGui::GetCursorScreenPos() };
	if (ImGui::Selectable("##Line", false, ImGuiSelectableFlags_AllowOverlap, { width, height }))
		story.Select(index);
	if (!ImGui::IsItemVisible()) return;

	if (hasFace)
		DrawFace(*pSpeaker, FindExpression(story, index, line), { corner.x + gap, corner.y + padding }, GetFaceSize());

	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	const ImVec2 name{ corner.x + left, corner.y + padding };
	pDrawList->AddText(name, pSpeaker ? ImGui::GetColorU32(ToImGui(pSpeaker->Accent)) : ImGui::GetColorU32(g_Red), line.Speaker.c_str());
	if (!line.Expression.empty())
		pDrawList->AddText({ name.x + ImGui::CalcTextSize(line.Speaker.c_str()).x + gap, name.y }, ImGui::GetColorU32(ImGuiCol_TextDisabled), line.Expression.c_str());
	DrawStyledText(line.Text, styles, { name.x, name.y + nameHeight }, textWidth);
}

void ScriptPanel::ShowLineEditor(StoryEditor& story, size_t index, const DialogueLine& line)
{
	const float gap{ ImGui::GetStyle().ItemSpacing.x };
	const ImVec2 corner{ ImGui::GetCursorScreenPos() };
	const float width{ ImGui::GetContentRegionAvail().x };

	// The background comes behind everything else, once it is known how high it is
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	pDrawList->ChannelsSplit(2);
	pDrawList->ChannelsSetCurrent(1);

	ImGui::Dummy({ 0.f, gap });
	const DialogueSpeaker* pSpeaker{ FindSpeaker(story, line.Speaker) };
	const bool hasFace{ pSpeaker && pSpeaker->pPortrait };
	const float left{ (hasFace ? GetLargeFaceSize() : GetFaceSize()) + gap * 2.f };
	const ImVec2 face{ corner.x + gap, ImGui::GetCursorScreenPos().y };
	if (hasFace)
		DrawFace(*pSpeaker, FindExpression(story, index, line), { face.x, face.y }, GetLargeFaceSize());

	ImGui::Indent(left);
	ShowCast(story, line);
	const std::uint32_t revision{ story.GetRevision() };
	if (ShowWords(story, width - left - gap))
	{
		DialogueLine changed{ line };
		changed.Text = m_Words;
		story.Change(DialogueText::WriteLine(changed));
		if (m_Words.ends_with(' '))
			story.EndStep(); // So that an undo takes back one word
		m_Revision = story.GetRevision();
	}
	if (story.GetRevision() == revision)
		ShowStyles(story, line);
	ShowButtons(story, index);
	ImGui::Unindent(left);

	const float faceBottom{ hasFace ? face.y + GetLargeFaceSize() : 0.f };
	const float bottom{ std::max(ImGui::GetCursorScreenPos().y, faceBottom) + gap };
	ImGui::Dummy({ 0.f, std::max(0.f, bottom - ImGui::GetCursorScreenPos().y) });

	pDrawList->ChannelsSetCurrent(0);
	const float rounding{ ImGui::GetStyle().FrameRounding };
	pDrawList->AddRectFilled(corner, { corner.x + width, bottom }, ImGui::GetColorU32(ImGuiCol_HeaderHovered), rounding);
	pDrawList->AddRectFilled(corner, { corner.x + gap / 2.f, bottom }, ImGui::GetColorU32(ImGuiCol_CheckMark), rounding);
	pDrawList->ChannelsMerge();

	if (m_IsScrolling && !ImGui::IsRectVisible(corner, { corner.x + width, bottom }))
		ImGui::SetScrollFromPosY(corner.y - ImGui::GetWindowPos().y, 0.4f);
	m_IsScrolling = false;
}

// Who says it, and with which face
void ScriptPanel::ShowCast(StoryEditor& story, const DialogueLine& line) const
{
	DialogueLine changed{ line };
	const float width{ ImGui::GetFontSize() * 9.f };

	ImGui::SetNextItemWidth(width);
	if (ImGui::BeginCombo("##Speaker", line.Speaker.c_str(), ImGuiComboFlags_HeightLarge))
	{
		const std::map<std::string, DialogueSpeaker> speakers{ story.GetCast().GetSpeakers().begin(), story.GetCast().GetSpeakers().end() };
		for (const auto& [name, speaker] : speakers)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ToImGui(speaker.Accent));
			if (ImGui::Selectable(name.c_str(), name == line.Speaker))
			{
				changed.Speaker = name;
				changed.Expression.clear(); // Everyone has their own faces
			}
			ImGui::PopStyleColor();
		}
		ImGui::EndCombo();
	}
	ImGui::SetItemTooltip("Who says it");

	const DialogueSpeaker* pSpeaker{ FindSpeaker(story, line.Speaker) };
	if (pSpeaker && pSpeaker->pPortrait && !pSpeaker->pPortrait->Expressions.empty())
	{
		constexpr const char* same{ "same face" };
		ImGui::SameLine();
		ImGui::SetNextItemWidth(width);
		if (ImGui::BeginCombo("##Face", line.Expression.empty() ? same : line.Expression.c_str(), ImGuiComboFlags_HeightLargest))
		{
			if (ImGui::Selectable(same, line.Expression.empty()))
				changed.Expression.clear();
			for (const std::string& expression : pSpeaker->pPortrait->Expressions)
			{
				const ImVec2 corner{ ImGui::GetCursorScreenPos() };
				const float size{ GetFaceSize() * 1.3f };
				ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, { 0.f, 0.5f });
				const std::string label{ std::string(18, ' ') + expression };
				if (ImGui::Selectable(label.c_str(), expression == line.Expression, 0, { 0.f, size }))
					changed.Expression = expression;
				ImGui::PopStyleVar();
				DrawFace(*pSpeaker, expression, { corner.x, corner.y }, size);
			}
			ImGui::EndCombo();
		}
		ImGui::SetItemTooltip("The face they make");
	}

	if (changed.Speaker != line.Speaker || changed.Expression != line.Expression)
	{
		story.EndStep();
		story.Change(DialogueText::WriteLine(changed));
		story.EndStep();
	}
}

bool ScriptPanel::ShowWords(StoryEditor& story, float width)
{
	constexpr ImGuiInputTextFlags flags{ ImGuiInputTextFlags_WordWrap | ImGuiInputTextFlags_CtrlEnterForNewLine | ImGuiInputTextFlags_NoUndoRedo
		| ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_CallbackAlways };
	const ImGuiID id{ ImGui::GetID("##Words") };
	if (m_IsTakingFocus)
	{
		// While someone types, ImGui has its own copy of the text
		if (ImGuiInputTextState* pState{ ImGui::GetInputTextState(id) })
			pState->ReloadUserBufAndMoveToEnd();
		ImGui::SetKeyboardFocusHere();
		m_IsTakingFocus = false;
	}

	// As high as the words need. A scroll bar would take some of the width.
	const ImVec2& padding{ ImGui::GetStyle().FramePadding };
	const float wrapWidth{ width - padding.x * 2.f - ImGui::GetStyle().ScrollbarSize };
	const float textHeight{ ImGui::CalcTextSize((m_Words + " ").c_str(), nullptr, false, wrapWidth).y };

	WordsInput input{ m_Words, m_Range, m_NextRange };
	const bool isChanged{ ImGui::InputTextMultiline("##Words", m_Words.data(), m_Words.capacity() + 1, { width, textHeight + padding.y * 2.f }, flags, UpdateWords, &input) };
	const bool isActive{ ImGui::IsItemActive() };

	// A line of the story can't have an end of a line in it, so that means something else
	const size_t lineEnd{ m_Words.find('\n') };
	if (lineEnd != std::string::npos)
	{
		const bool isSplitting{ ImGui::IsKeyDown(ImGuiMod_Ctrl) && ImGui::IsKeyPressed(ImGuiKey_Enter) };
		m_Words.erase(std::ranges::remove(m_Words, '\r').begin(), m_Words.end());
		if (isSplitting)
		{
			m_Words.erase(lineEnd, 1);
			story.Split(lineEnd);
			return false;
		}
		std::ranges::replace(m_Words, '\n', ' '); // Several lines from somewhere else
		m_NextRange = TextRange{ m_Words.size(), m_Words.size() };
		m_IsTakingFocus = true;
	}

	if (isActive && !ImGui::GetIO().KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false)))
		story.SelectNext(ImGui::GetIO().KeyShift ? -1 : 1);
	return isChanged;
}

// A button for each style. It works on the words that are selected, or on the word where the cursor is.
void ScriptPanel::ShowStyles(StoryEditor& story, const DialogueLine& line)
{
	std::string text{ m_Words };
	const std::map<std::string, TextStyle> styles{ story.GetCast().GetTextStyles().begin(), story.GetCast().GetTextStyles().end() };
	auto showButton = [isFirst = true](const std::string& name) mutable
		{
			if (!isFirst)
				ImGui::SameLine();
			isFirst = false;
			if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(name.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.f)
				ImGui::NewLine();
			return ImGui::SmallButton(name.c_str());
		};

	for (const auto& [name, style] : styles)
	{
		ImGui::PushStyleColor(ImGuiCol_Text, style.Color ? ToImGui(*style.Color) : ImGui::GetStyleColorVec4(ImGuiCol_Text));
		if (showButton(name))
			ToggleStyle(text, m_Range, name);
		ImGui::PopStyleColor();
		ImGui::SetItemTooltip("For the words you select, or the word with the cursor. Again takes it away.");
	}
	if (showButton("pause"))
		InsertPause(text, m_Range);
	ImGui::SetItemTooltip("A short silence where the cursor is");
	if (text == m_Words) return;

	DialogueLine changed{ line };
	changed.Text = text;
	story.EndStep();
	story.Change(DialogueText::WriteLine(changed)); // The words follow in the next frame
	story.EndStep();
}

void ScriptPanel::ShowButtons(StoryEditor& story, size_t index) const
{
	if (ImGui::SmallButton("Play from this line"))
		story.PlayFrom(index);
	ImGui::SetItemTooltip("F5. It saves first.");
	ImGui::SameLine();
	if (ImGui::SmallButton("New line"))
		story.Split(m_Words.size());
	ImGui::SetItemTooltip("Ctrl+Enter also splits a line in two, where the cursor is");
	ImGui::SameLine();
	ImGui::BeginDisabled(!story.CanDelete());
	if (ImGui::SmallButton("Delete"))
		story.Delete();
	ImGui::EndDisabled();
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && !story.CanDelete())
		ImGui::SetTooltip("The answers belong to this line");
}

void ScriptPanel::ShowChoice(StoryEditor& story, size_t index, const DialogueChoice& choice)
{
	const DialogueText::Line line{ story.GetText().GetLines()[index] };
	const float left{ GetFaceSize() + ImGui::GetStyle().ItemSpacing.x * 2.f };
	ImGui::Indent(left);

	ImGui::AlignTextToFramePadding();
	ImGui::TextDisabled("%s", choice.Mark.empty() ? "?" : choice.Mark.c_str());
	ImGui::SameLine();

	const float linkWidth{ ImGui::CalcTextSize(GetLabel(choice.Section).c_str()).x + ImGui::GetFontSize() * 3.f };
	const float width{ std::max(ImGui::GetContentRegionAvail().x - linkWidth, ImGui::GetFontSize() * 8.f) };
	if (story.GetSelected() == index)
	{
		if (ShowWords(story, width))
		{
			story.Change(DialogueText::WriteChoice(line.Text, m_Words));
			m_Revision = story.GetRevision();
		}
	}
	else
	{
		ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, { 0.f, 0.5f });
		if (ImGui::Button((choice.Text + "##Choice").c_str(), { width, 0.f }))
			story.Select(index);
		ImGui::PopStyleVar();
	}

	ImGui::SameLine();
	if (choice.IsLocked())
		ImGui::TextDisabled("locked");
	else if (ShowLink(choice.Section))
		story.Open(choice.Section);

	const std::string condition{ FindCondition(line.Text) };
	if (!condition.empty())
		ImGui::TextDisabled("%s", condition.c_str());
	ImGui::Unindent(left);
}

// Everything that isn't said: what the game does, where the story goes on, and the notes of the writer
void ScriptPanel::ShowDirection(StoryEditor& story, const DialogueText::Line& line) const
{
	const float left{ GetFaceSize() + ImGui::GetStyle().ItemSpacing.x * 2.f };
	if (const auto pJump{ std::get_if<DialogueJump>(&line.Meaning) })
	{
		ImGui::Indent(left);
		ImGui::TextDisabled("Goes on in");
		ImGui::SameLine();
		const std::string section{ pJump->Section };
		if (ShowLink(section))
			story.Open(section);
		if (!pJump->Condition.empty())
		{
			ImGui::SameLine();
			ImGui::TextDisabled("%s", FindCondition(line.Text).c_str());
		}
		ImGui::Unindent(left);
	}
	else if (m_IsShowingDirections && !line.Text.empty())
	{
		ImGui::Indent(left);
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
		ImGui::PushFont(ImGuiLayer::GetCodeFont(), ImGui::GetStyle().FontSizeBase * 0.85f);
		ImGui::TextWrapped("%s", line.Text.c_str());
		ImGui::PopFont();
		ImGui::PopStyleColor();
		ImGui::Unindent(left);
	}
}
