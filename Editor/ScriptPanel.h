#pragma once
#include <cstdint>
#include <optional>
#include <string>

#include "Editor/StoryEditor.h"
#include "Editor/StyleTags.h"

namespace tyche
{
	class DocumentTabs;

	/**
	 * The section of the story that is open, like the script of a play. A click on a line makes it possible to write in it.
	 */
	class ScriptPanel final
	{
	public:
		static constexpr const char* Name{ "Script" };

		void Show(StoryEditor& story, DocumentTabs& documents);
		bool IsFocused() const { return m_IsFocused; }

	private:
		// Lets go of the words when someone went to another line, or when an undo changed them
		void Follow(const StoryEditor& story);
		void ShowHeader(StoryEditor& story, DocumentTabs& documents, const DialogueText::Section& section);
		void ShowOrigins(StoryEditor& story, const DialogueText::Section& section);

		void ShowRow(StoryEditor& story, size_t index);
		void ShowLine(StoryEditor& story, size_t index, const DialogueLine& line) const;
		void ShowChoice(StoryEditor& story, size_t index, const DialogueChoice& choice);
		void ShowDirection(StoryEditor& story, const DialogueText::Line& line) const;
		void ShowMistake(const StoryEditor& story, const DialogueText::Line& line) const;

		// The line that is selected
		void ShowLineEditor(StoryEditor& story, size_t index, const DialogueLine& line);
		void ShowCast(StoryEditor& story, const DialogueLine& line) const;
		void ShowStyles(StoryEditor& story, const DialogueLine& line);
		void ShowButtons(StoryEditor& story, size_t index) const;
		// Returns true when someone changed the words
		bool ShowWords(StoryEditor& story, float width);

		bool m_IsFocused{};
		bool m_IsShowingDirections{};

		std::string m_Words{}; // What someone is typing. The file gets it without the spaces around it.
		TextRange m_Range{}; // What is selected in it
		std::optional<TextRange> m_NextRange{}; // To select in the next frame
		bool m_IsTakingFocus{};
		bool m_IsScrolling{};

		// What the words belong to
		std::string m_File{};
		std::string m_Section{};
		std::optional<size_t> m_Line{};
		std::uint32_t m_Revision{};

		std::vector<std::string> m_Origins{};
		std::string m_OriginsSection{};
		std::uint32_t m_OriginsRevision{};
	};
}
