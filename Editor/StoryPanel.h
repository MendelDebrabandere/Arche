#pragma once
#include <cstdint>
#include <string>
#include <glm/vec2.hpp>

#include "Editor/StoryGraph.h"

struct ImVec2;

namespace tyche
{
	class StoryEditor;

	/**
	 * Every file of the story in a list, and the sections of the open one as blocks with arrows. A click on a block opens it
	 * in the script.
	 */
	class StoryPanel final
	{
	public:
		static constexpr const char* Name{ "Story" };

		void Show(StoryEditor& story);
		bool IsFocused() const { return m_IsFocused; }

	private:
		void ShowFiles(StoryEditor& story) const;
		void ShowGraph(StoryEditor& story);
		void Follow(const StoryEditor& story, const glm::vec2& room);
		void MoveView(const glm::vec2& corner, bool isHovered);

		void DrawGrid(const glm::vec2& corner, const glm::vec2& room) const;
		void DrawArrows(const std::string& selected) const;
		void DrawBlock(const StoryEditor& story, const StoryGraph::Block& block, bool isSelected) const;
		// Returns the section that the mouse is on: a block, or the row that leads somewhere else
		std::string FindSection(const glm::vec2& mouse) const;

		float GetScale() const; // Pixels for each unit of the graph
		ImVec2 ToScreen(const glm::vec2& position) const;

		bool m_IsFocused{};
		StoryGraph m_Graph{};
		std::string m_File{};
		std::string m_Section{};
		std::uint32_t m_Revision{};

		float m_FontSize{};
		float m_Zoom{ 1.f };
		glm::vec2 m_View{}; // What is at the top left
		glm::vec2 m_Corner{}; // Where that is on the screen
		bool m_IsDragging{};
	};
}
