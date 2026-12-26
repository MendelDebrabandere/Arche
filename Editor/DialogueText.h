#pragma once
#include <filesystem>
#include <string>
#include <variant>
#include <vector>

#include "Tyche/Dialogue/DialogueScript.h"

namespace tyche
{
	/**
	 * A file with a conversation as lines of text, for someone who changes it. Every other line stays exactly as it is, so
	 * comments and empty lines survive. See DialogueScript for the format.
	 */
	class DialogueText final
	{
	public:
		struct SectionStart
		{
			std::string Name{};
		};

		// Nothing is for an empty line or a comment
		using Content = std::variant<std::monostate, SectionStart, DialogueLine, DialogueChoice, DialogueCommand, DialogueJump>;

		struct Line
		{
			std::string Text{}; // Without the end of the line
			Content Meaning{};
			std::string Mistake{}; // Why this line can't be read, or nothing
		};

		// From the line with the # up to the end. The comments right above a # belong to the section that starts there.
		struct Section
		{
			std::string Name{};
			size_t Start{};
			size_t End{}; // One after the last line
		};

		explicit DialogueText(const std::filesystem::path& file);

		const std::vector<Line>& GetLines() const { return m_Lines; }
		const std::vector<Section>& GetSections() const { return m_Sections; }

		// Puts other lines in the place of these ones
		void Replace(size_t start, size_t count, const std::vector<std::string>& texts);

		// How to write these in a file. The first keeps everything around the text of the choice.
		static std::string WriteChoice(const std::string& line, const std::string& text);
		static std::string WriteLine(const DialogueLine& line);

		bool HasChanges() const { return m_HasChanges; }
		// Throws an error when another program changed the file, instead of undoing what that did
		void Save();
		// Returns true when there was something new. What isn't saved yet stays.
		bool Reload();

	private:
		void Read();
		std::string GetText() const;
		void FindSections();
		static Line ParseLine(const std::string& text);

		std::filesystem::path m_File{};
		std::string m_FileText{}; // Exactly what is in the file
		std::string m_SavedText{};
		std::string m_LineEnd{ "\n" };
		std::vector<Line> m_Lines{};
		std::vector<Section> m_Sections{};
		bool m_HasChanges{};
	};
}
