#pragma once
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace arche
{
	struct DialogueLine
	{
		std::string Speaker{};
		std::string Expression{}; // Empty keeps the last one
		std::string Text{};
	};

	struct DialogueChoice
	{
		std::string Mark{};
		std::string Text{};
		std::string Section{}; // Where the dialogue goes on when this is picked
	};

	struct DialogueCommand
	{
		std::string Name{};
		std::vector<std::string> Arguments{};
	};

	struct DialogueJump
	{
		std::string Section{};
	};

	using DialogueChoices = std::vector<DialogueChoice>;
	using DialogueStep = std::variant<DialogueLine, DialogueChoices, DialogueCommand, DialogueJump>;
	using DialogueSection = std::vector<DialogueStep>;

	/**
	 * A conversation, read from a text file that is easy to write by hand:
	 *
	 * // A note for the writer
	 * # greeting                          starts a section
	 * @walk guard gate                    a command for the game, "with quotes" around longer arguments
	 * GUARD (stern): Who goes there?      a line, with an optional expression
	 * ? [honest] A friend -> friend       a choice, with a mark and the section it leads to
	 * ? [lie] Nobody -> nobody
	 *
	 * # friend
	 * GUARD: Then come in.
	 * -> inside                           goes on in another section
	 */
	class DialogueScript final
	{
	public:
		DialogueScript() = default;

		// Throws an error with the line number when something in the file is wrong
		explicit DialogueScript(const std::string& fullPath);

		const DialogueSection& GetSection(const std::string& name) const;
		const std::unordered_map<std::string, DialogueSection>& GetSections() const { return m_Sections; }

	private:
		static DialogueStep ParseStep(const std::string& line);
		static DialogueChoice ParseChoice(const std::string& line);
		static DialogueCommand ParseCommand(const std::string& line);
		static DialogueLine ParseLine(const std::string& line);

		void CheckSectionsExist() const;

		std::unordered_map<std::string, DialogueSection> m_Sections{};
	};
}
