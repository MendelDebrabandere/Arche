#include "Editor/StoryPanel.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <glm/common.hpp>
#include <imgui.h>

#include "Editor/Labels.h"
#include "Editor/StoryEditor.h"
#include "Editor/StyledTextView.h"

using namespace tyche;

namespace
{
	constexpr float g_MinZoom{ 0.25f };
	constexpr float g_MaxZoom{ 1.5f };
	constexpr float g_Padding{ 0.5f }; // Inside a block

	// "Story/AfterSchool.txt" becomes "After School"
	std::string GetFileLabel(const std::string& file)
	{
		std::string label{};
		for (const char letter : std::filesystem::path{ file }.stem().string())
		{
			if (std::isupper(static_cast<unsigned char>(letter)) && !label.empty())
				label += ' ';
			label += letter;
		}
		label.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(label.front())));
		return label;
	}
}

void StoryPanel::Show(StoryEditor& story)
{
	m_IsFocused = false;
	if (ImGui::Begin(Name, nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
	{
		m_IsFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
		if (ImGui::BeginChild("Files", { ImGui::GetFontSize() * 9.f, 0.f }, ImGuiChildFlags_ResizeX))
			ShowFiles(story);
		ImGui::EndChild();

		ImGui::SameLine();
		if (ImGui::BeginChild("Graph", {}, 0, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
			ShowGraph(story);
		ImGui::EndChild();
	}
	ImGui::End();
}

void StoryPanel::ShowFiles(StoryEditor& story) const
{
	for (const StorySettings::Part& part : story.GetSettings().Parts)
	{
		// The other parts stay closed until someone wants to see them, or goes there
		const bool isHere{ std::ranges::find(part.Files, story.GetFile()) != part.Files.end() };
		if (isHere && story.GetFile() != m_File)
			ImGui::SetNextItemOpen(true);
		if (!ImGui::TreeNodeEx(part.Name.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth)) continue;

		for (const std::string& file : part.Files)
		{
			std::string label{ GetFileLabel(file) };
			if (story.GetText(file).HasChanges())
				label += " *";
			if (ImGui::Selectable((label + "##" + file).c_str(), file == story.GetFile()))
				story.OpenFile(file);
		}
		ImGui::TreePop();
	}
}

float StoryPanel::GetScale() const
{
	return m_FontSize * m_Zoom;
}

ImVec2 StoryPanel::ToScreen(const glm::vec2& position) const
{
	const glm::vec2 screen{ m_Corner + (position - m_View) * GetScale() };
	return { std::round(screen.x), std::round(screen.y) };
}

void StoryPanel::ShowGraph(StoryEditor& story)
{
	const glm::vec2 room{ std::max(ImGui::GetContentRegionAvail().x, 1.f), std::max(ImGui::GetContentRegionAvail().y, 1.f) };
	m_Corner = { ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y };
	m_FontSize = ImGui::GetFontSize();
	Follow(story, room);

	ImGui::InvisibleButton("##Canvas", { room.x, room.y }, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
	const bool isHovered{ ImGui::IsItemHovered() };
	MoveView(m_Corner, isHovered);

	DrawGrid(m_Corner, room);
	DrawArrows(m_Section);
	for (const StoryGraph::Block& block : m_Graph.GetBlocks())
	{
		const ImVec2 start{ ToScreen(block.Position) };
		const ImVec2 end{ ToScreen(block.Position + glm::vec2{ StoryGraph::Width, block.Height }) };
		if (ImGui::IsRectVisible(start, end))
			DrawBlock(story, block, block.Section == m_Section);
	}

	const std::string section{ isHovered ? FindSection((glm::vec2{ ImGui::GetMousePos().x, ImGui::GetMousePos().y } - m_Corner) / GetScale() + m_View) : "" };
	if (section.empty()) return;

	ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
	if (story.FindFile(section) != story.GetFile() && !m_IsDragging)
		ImGui::SetTooltip("Goes to %s", story.FindFile(section).c_str());
	if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !m_IsDragging)
		story.Open(section);
}

// Makes sure that the open section is in view, wherever someone opened it
void StoryPanel::Follow(const StoryEditor& story, const glm::vec2& room)
{
	const bool isOtherFile{ m_File != story.GetFile() };
	if (isOtherFile || m_Revision != story.GetRevision())
	{
		m_Graph = { story, story.GetFile() };
		m_File = story.GetFile();
		m_Revision = story.GetRevision();
	}

	const std::string section{ story.GetSection() ? story.GetSection()->Name : "" };
	if (!isOtherFile && m_Section == section) return;
	m_Section = section;

	const auto& blocks{ m_Graph.GetBlocks() };
	const auto it{ std::ranges::find(blocks, section, &StoryGraph::Block::Section) };
	if (it == blocks.end()) return;

	const glm::vec2 size{ room / GetScale() };
	const glm::vec2 end{ it->Position + glm::vec2{ StoryGraph::Width, it->Height } };
	const bool isInView{ it->Position.x >= m_View.x && it->Position.y >= m_View.y && end.x <= m_View.x + size.x && end.y <= m_View.y + size.y };
	if (isOtherFile || !isInView)
	{
		constexpr glm::vec2 margin{ 2.f, 2.f };
		const glm::vec2 middle{ (it->Position + end - size) / 2.f };
		m_View = isOtherFile ? it->Position - margin : middle;
	}
}

void StoryPanel::MoveView(const glm::vec2& corner, bool isHovered)
{
	const ImGuiIO& io{ ImGui::GetIO() };
	if (ImGui::IsItemActive())
	{
		m_IsDragging |= ImGui::IsMouseDragging(ImGuiMouseButton_Left) || ImGui::IsMouseDragging(ImGuiMouseButton_Right) || ImGui::IsMouseDragging(ImGuiMouseButton_Middle);
		if (m_IsDragging)
			m_View -= glm::vec2{ io.MouseDelta.x, io.MouseDelta.y } / GetScale();
	}
	else if (!ImGui::IsItemDeactivated())
		m_IsDragging = false;

	if (isHovered && io.MouseWheel != 0.f)
	{
		// What is under the mouse stays there
		const glm::vec2 mouse{ glm::vec2{ io.MousePos.x, io.MousePos.y } - corner };
		const glm::vec2 position{ m_View + mouse / GetScale() };
		m_Zoom = std::clamp(m_Zoom * std::pow(1.15f, io.MouseWheel), g_MinZoom, g_MaxZoom);
		m_View = position - mouse / GetScale();
	}
}

void StoryPanel::DrawGrid(const glm::vec2& corner, const glm::vec2& room) const
{
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	const ImVec2 end{ corner.x + room.x, corner.y + room.y };
	pDrawList->AddRectFilled({ corner.x, corner.y }, end, ImGui::GetColorU32(ImGuiCol_FrameBg));

	constexpr float size{ 4.f };
	const ImU32 color{ ImGui::GetColorU32(ImGuiCol_Text, 0.04f) };
	for (float x{ std::ceil(m_View.x / size) * size }; ToScreen({ x, 0.f }).x < end.x; x += size)
		pDrawList->AddLine({ ToScreen({ x, 0.f }).x, corner.y }, { ToScreen({ x, 0.f }).x, end.y }, color);
	for (float y{ std::ceil(m_View.y / size) * size }; ToScreen({ 0.f, y }).y < end.y; y += size)
		pDrawList->AddLine({ corner.x, ToScreen({ 0.f, y }).y }, { end.x, ToScreen({ 0.f, y }).y }, color);
}

void StoryPanel::DrawArrows(const std::string& selected) const
{
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	const auto& blocks{ m_Graph.GetBlocks() };
	for (const StoryGraph::Block& block : blocks)
	{
		for (size_t i{}; i < block.Exits.size(); ++i)
		{
			if (block.Exits[i].Target < 0) continue;
			const StoryGraph::Block& target{ blocks[static_cast<size_t>(block.Exits[i].Target)] };

			// The ones of the open section stand out
			const bool isSelected{ block.Section == selected || target.Section == selected };
			const ImU32 color{ isSelected ? ImGui::GetColorU32(ImGuiCol_CheckMark) : ImGui::GetColorU32(ImGuiCol_Text, 0.35f) };
			const glm::vec2 start{ block.Position + glm::vec2{ StoryGraph::Width, StoryGraph::GetExitHeight(i) } };
			const glm::vec2 end{ target.Position + glm::vec2{ 0.f, StoryGraph::HeaderHeight / 2.f } };
			const float bend{ std::clamp(std::abs(end.x - start.x) / 2.f, 2.5f, 12.f) };
			const float width{ std::max(1.f, 2.f * m_Zoom) };
			pDrawList->AddBezierCubic(ToScreen(start), ToScreen(start + glm::vec2{ bend, 0.f }), ToScreen(end - glm::vec2{ bend, 0.f }), ToScreen(end), color, width);

			constexpr float tip{ 0.45f };
			pDrawList->AddTriangleFilled(ToScreen(end), ToScreen(end + glm::vec2{ -tip * 1.4f, -tip }), ToScreen(end + glm::vec2{ -tip * 1.4f, tip }), color);
		}
	}
}

void StoryPanel::DrawBlock(const StoryEditor& story, const StoryGraph::Block& block, bool isSelected) const
{
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	const float scale{ GetScale() };
	const float rounding{ 0.3f * scale };
	const ImVec2 start{ ToScreen(block.Position) };
	const ImVec2 end{ ToScreen(block.Position + glm::vec2{ StoryGraph::Width, block.Height }) };
	const float headerBottom{ ToScreen(block.Position + glm::vec2{ 0.f, StoryGraph::HeaderHeight }).y };

	pDrawList->AddRectFilled(start, end, ImGui::GetColorU32(ImGuiCol_WindowBg), rounding);
	pDrawList->AddRectFilled(start, { end.x, headerBottom }, ImGui::GetColorU32(ImGuiCol_Header), rounding, ImDrawFlags_RoundTop);
	pDrawList->AddRect(start, end, ImGui::GetColorU32(isSelected ? ImGuiCol_CheckMark : ImGuiCol_ButtonHovered), rounding, isSelected ? 2.5f : 1.f);

	ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * m_Zoom);
	const float padding{ g_Padding * scale };
	const auto drawText = [&](const glm::vec2& position, const std::string& text, ImU32 color)
		{
			const ImVec4 area{ start.x, start.y, end.x - padding, end.y };
			pDrawList->AddText(nullptr, 0.f, { position.x, position.y }, color, text.c_str(), nullptr, 0.f, &area);
		};
	const float lineOffset{ (StoryGraph::RowHeight * scale - ImGui::GetFontSize()) / 2.f };
	const ImU32 textColor{ ImGui::GetColorU32(ImGuiCol_Text) };
	const ImU32 dimColor{ ImGui::GetColorU32(ImGuiCol_TextDisabled) };
	drawText({ start.x + padding, start.y + (headerBottom - start.y - ImGui::GetFontSize()) / 2.f }, GetLabel(block.Section), IM_COL32_WHITE);

	// The first words, as far as they fit
	const ImVec2 text{ start.x + padding, headerBottom + padding * 0.5f };
	if (block.Speaker.empty())
		drawText({ text.x, text.y }, "Nobody talks here", dimColor);
	else
	{
		const float textWidth{ StoryGraph::Width * scale - padding * 2.f };
		pDrawList->PushClipRect({ text.x, text.y }, { end.x - padding, text.y + ImGui::GetFontSize() + ImGui::GetTextLineHeightWithSpacing() }, true);
		DrawStyledText(block.Text, story.GetCast().GetTextStyles(), { text.x, text.y }, textWidth);
		pDrawList->PopClipRect();
	}

	for (size_t i{}; i < block.Exits.size(); ++i)
	{
		const StoryGraph::Exit& exit{ block.Exits[i] };
		const float top{ ToScreen(block.Position + glm::vec2{ 0.f, StoryGraph::GetExitHeight(i) - StoryGraph::RowHeight / 2.f }).y };
		pDrawList->AddLine({ start.x, top }, { end.x, top }, ImGui::GetColorU32(ImGuiCol_Separator));

		// A section in another file has no arrow, so its name is here
		const bool isElsewhere{ exit.Target < 0 };
		const std::string label{ isElsewhere ? "> " + GetLabel(exit.Section) + (exit.Label.empty() ? "" : "  " + exit.Label) : exit.Label };
		drawText({ start.x + padding, top + lineOffset }, label.empty() ? "goes on" : label, isElsewhere ? ImGui::GetColorU32({ 0.4f, 0.7f, 1.f, 1.f }) : label.empty() ? dimColor : textColor);
	}
	ImGui::PopFont();
}

std::string StoryPanel::FindSection(const glm::vec2& mouse) const
{
	for (const StoryGraph::Block& block : m_Graph.GetBlocks())
	{
		const glm::vec2 position{ mouse - block.Position };
		if (position.x < 0.f || position.y < 0.f || position.x > StoryGraph::Width || position.y > block.Height) continue;

		for (size_t i{}; i < block.Exits.size(); ++i)
		{
			const bool isOnRow{ std::abs(position.y - StoryGraph::GetExitHeight(i)) < StoryGraph::RowHeight / 2.f };
			if (isOnRow && block.Exits[i].Target < 0) return block.Exits[i].Section;
		}
		return block.Section;
	}
	return {};
}
