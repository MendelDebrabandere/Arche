#pragma once
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "Tyche/Dialogue/DialogueMemory.h"

namespace tyche
{
	struct DialogueLine
	{
		std::string Speaker{};
		std::string Expression{}; // Empty keeps the last one
		std::string Text{};
		std::string Location{}; // The file and line it comes from, for in an error
	};

	struct DialogueChoice
	{
		std::string Mark{};
		std::string Text{};
		std::string Section{}; // Where the dialogue goes on when this is picked. Empty for a locked choice.
		DialogueCondition Condition{}; // It is only offered when this holds

		// The player can see a locked choice, but can't pick it
		bool IsLocked() const { return Section.empty(); }
	};

	struct DialogueCommand
	{
		std::string Name{};
		std::vector<std::string> Arguments{};
		DialogueCondition Condition{}; // Without it, this always happens
		std::string Location{}; // The file and line it comes from, for in an error
	};

	struct DialogueJump
	{
		std::string Section{};
		DialogueCondition Condition{}; // Without it, the dialogue just goes on with the next step
	};

	using DialogueChoices = std::vector<DialogueChoice>;
	using DialogueStep = std::variant<DialogueLine, DialogueChoices, DialogueCommand, DialogueJump>;
	using DialogueSection = std::vector<DialogueStep>;

	/**
	 * A conversation, read from text files that are easy to write by hand:
	 *
	 * // A note for the writer
	 * # greeting                          starts a section
	 * @walk guard gate                    a command for the game, "with quotes" around longer arguments
	 * @open gate if trust >= 3             a command that only happens if the DialogueMemory holds this
	 * GUARD (stern): Who goes there?      a line, with an optional expression
	 * ? [honest] A friend -> friend       a choice, with a mark and the section it leads to
	 * ? [lie] Nobody -> nobody
	 * ? [lie] Me again -> friend if met_guard
	 * ? [honest] Lost -x                  a locked choice, which shows up but can't be picked
	 *
	 * # friend
	 * GUARD: Then come in. {pause} {shake Quickly!}      with tags for how the words look, see ParseStyledText
	 * -> party if trust >= 3              goes on in another section, with a condition too
	 * -> inside
	 */
	class DialogueScript final
	{
	public:
		DialogueScript() = default;

		// The files can use each other's sections.
		// Throws an error with the line number when something in a file is wrong.
		explicit DialogueScript(const std::vector<std::string>& fullPaths);

		const DialogueSection& GetSection(const std::string& name) const;
		const std::unordered_map<std::string, DialogueSection>& GetSections() const { return m_Sections; }

		// For a section that isn't in a file. It replaces the one that has this name already.
		void SetSection(const std::string& name, const DialogueSection& section) { m_Sections[name] = section; }

		// These read one line. A choice is a line that starts with a ?, and a step is any other one.
		static DialogueStep ParseStep(const std::string& line, const std::string& location = {});
		static DialogueChoice ParseChoice(const std::string& line);

	private:
		void AddFile(const std::string& fullPath);

		static DialogueCommand ParseCommand(const std::string& line);
		static DialogueLine ParseLine(const std::string& line);

		void CheckSectionsExist() const;

		std::unordered_map<std::string, DialogueSection> m_Sections{};
	};
}
