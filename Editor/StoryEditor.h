#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "Tyche/Core/Game.h"
#include "Tyche/Dialogue/DialogueComponent.h"
#include "Editor/DialogueText.h"
#include "Editor/EditHistory.h"

namespace tyche
{
	// A step of a section, to start playing from
	struct StoryPosition
	{
		std::string Section{};
		size_t Step{};
	};

	// What the editor has to know about the conversations of a game
	struct StorySettings
	{
		struct Part
		{
			std::string Name{};
			std::vector<std::string> Files{}; // In the order of the story, seen from the data folder
		};
		std::vector<Part> Parts{}; // Such as the chapters. A section in one of them can lead to a section in another one.

		// Adds the speakers and the text styles, the same way as for the game
		std::function<void(DialogueComponent& dialogue)> AddCast{};
		// The commands that lead to another section, with the name of that section as their last argument
		std::vector<std::string> LinkCommands{};
		// Starts the game in the middle of a conversation
		std::function<std::unique_ptr<Game>(const StoryPosition& start)> CreateGame{};
	};

	/**
	 * The conversations that are being edited: every file of them, the section that is open in it, and every change so far.
	 * The panels show this, and everything they do to a file goes through here.
	 */
	class StoryEditor final
	{
	public:
		using Line = DialogueText::Line;
		using Section = DialogueText::Section;

		// A way out of a section
		struct Link
		{
			size_t Line{}; // Where in the file it is written
			std::string Section{};
		};

		// Opens the first section of the first file
		explicit StoryEditor(StorySettings settings);

		const StorySettings& GetSettings() const { return m_Settings; }
		const DialogueComponent& GetCast() const { return m_Cast; }

		// The section that is open. A file without any sections has none.
		void Open(const std::string& section);
		void OpenFile(const std::string& file);
		const std::string& GetFile() const { return m_File; }
		const DialogueText& GetText() const { return m_Texts.at(m_File); }
		const Section* GetSection() const { return FindSection(m_File, m_Section); }

		// Which file this section is in, or nothing when it doesn't exist
		std::string FindFile(const std::string& section) const;
		const DialogueText& GetText(const std::string& file) const { return m_Texts.at(file); }
		std::vector<Link> GetLinks(const std::string& file, const Section& section) const;
		// The sections that lead to this one
		std::vector<std::string> GetOrigins(const std::string& section) const;

		// The line that someone is writing in, if there is one
		void Select(std::optional<size_t> line);
		std::optional<size_t> GetSelected() const { return m_Selected; }
		// The one above or below it that has something to write
		void SelectNext(int direction);

		// These are for the line that is selected
		void Change(const std::string& text);
		void Split(size_t position); // The rest of its words go to a new line, by the same speaker
		void Delete();
		bool CanDelete() const;

		void EndStep() { m_History.EndStep(); }
		void Undo();
		void Redo();
		bool CanUndo() const { return m_History.GetNextUndo() != nullptr; }
		bool CanRedo() const { return m_History.GetNextRedo() != nullptr; }

		// What is wrong with this line, or nothing
		std::string FindMistake(const Line& line) const;

		bool HasUnsavedChanges() const;
		// Throws an error when a file can't be saved
		void Save();
		// Another program changed this file
		void Reload(const std::string& file);
		// Another number after every change
		std::uint32_t GetRevision() const { return m_Revision; }

		// Play the game from this line, once the editor gets to it
		void PlayFrom(size_t line);
		std::optional<StoryPosition> TakePlayRequest();

	private:
		const Section* FindSection(const std::string& file, const std::string& section) const;
		void Replace(size_t start, size_t count, const std::vector<std::string>& texts);
		void ShowChange(const EditCommand& command);
		std::string FindTextMistake(const DialogueLine& line) const;

		StorySettings m_Settings{};
		DialogueComponent m_Cast{}; // Never plays anything
		std::map<std::string, DialogueText> m_Texts{};
		EditHistory m_History{};
		std::uint32_t m_Revision{};

		std::string m_File{};
		std::string m_Section{};
		std::optional<size_t> m_Selected{};
		std::optional<StoryPosition> m_PlayRequest{};
	};
}
