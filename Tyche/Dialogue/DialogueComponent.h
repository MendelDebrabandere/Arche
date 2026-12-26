#pragma once
#include <deque>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "Tyche/Dialogue/DialogueMemory.h"
#include "Tyche/Dialogue/DialogueScript.h"
#include "Tyche/Dialogue/DialogueSpeaker.h"
#include "Tyche/Scene/Component.h"
#include "Tyche/Text/StyledText.h"

namespace tyche
{
	// Something that was said, or an answer that the player picked
	struct DialogueRecord
	{
		std::string Speaker{}; // Who said it, or picked it
		std::string Name{}; // What they were called at that moment
		std::string Text{}; // Without the tags
		bool IsAnswer{};
	};

	/**
	 * Plays a dialogue script. It knows what is being said, and leaves showing it to the DialogueBoxComponent.
	 */
	class DialogueComponent final : public Component
	{
	public:
		// The dialogue goes on once this returns true. An empty condition doesn't wait.
		using Condition = std::function<bool()>;
		using CommandHandler = std::function<Condition(const std::vector<std::string>& arguments)>;

		void AddSpeaker(const std::string& name, const DialogueSpeaker& speaker) { m_Speakers[name] = speaker; }
		void AddCommand(const std::string& name, const CommandHandler& handler) { m_Commands[name] = handler; }
		// This speaker is called something else until the memory has the fact, for people whose name isn't known yet
		void SetStranger(const std::string& speaker, const std::string& fact, const std::string& description);
		// For the {tags} in the lines, see ParseStyledText
		void AddTextStyle(const std::string& name, const TextStyle& style) { m_TextStyles[name] = style; }

		// Add the speakers, commands and text styles first, because this checks that the script only uses known ones.
		// Ends the conversation that is playing.
		void SetScript(DialogueScript script);
		// For a script that was changed while it plays. The conversation stays where it is: a line starts again, and a command
		// that takes time goes on. When there is a mistake in the new script, it throws an error and the old one stays.
		// Call this during the update, because nobody can keep a line of the old script.
		void ReplaceScript(DialogueScript script);

		// Can also be used to leave a command that is still waiting. It can start in the middle, but not at the choices of a line.
		void Start(const std::string& section, size_t step = 0);

		// Plays another section first. When that ends without going anywhere else, what it interrupted starts again.
		void Interrupt(const std::string& section);

		// Where someone who starts this section ends up right now, because of the jumps at the top of it
		std::string FollowJumps(std::string section) const;

		void Update() override;

		// False once the conversation has ended. While it waits for a command, nobody says anything but it is still playing.
		bool IsPlaying() const { return m_Next.pSection != nullptr; }

		// Goes on after a line without choices
		void Continue();
		// Whoever picks it is only for the history
		void Choose(size_t choiceIndex, const std::string& speaker = {});

		// What is being said right now, or nullptr
		const DialogueLine* GetLine() const { return m_pLine; }
		// The choices that come with the line, or nullptr
		const DialogueChoices* GetChoices() const { return m_Choices.empty() ? nullptr : &m_Choices; }

		const DialogueSpeaker& GetSpeaker(const std::string& name) const { return m_Speakers.at(name); }
		const std::unordered_map<std::string, DialogueSpeaker>& GetSpeakers() const { return m_Speakers; }
		// What to call this speaker right now
		const std::string& GetName(const std::string& speaker) const;
		const TextStyles& GetTextStyles() const { return m_TextStyles; }

		// The last things that were said, with the newest at the end
		const std::deque<DialogueRecord>& GetHistory() const { return m_History; }
		void ClearHistory() { m_History.clear(); }

		// The conditions in the script are about this
		DialogueMemory& GetMemory() { return m_Memory; }

	private:
		struct Bookmark
		{
			const DialogueSection* pSection{};
			size_t Step{};
		};

		struct Stranger
		{
			std::string Fact{};
			std::string Description{};
		};

		void GoTo(const Bookmark& bookmark);
		void Record(const std::string& speaker, const std::string& text, bool isAnswer);
		// The same step in another version of the script
		Bookmark FindAgain(const Bookmark& bookmark, const DialogueScript& script) const;
		void CheckScript(const DialogueScript& script) const;
		void CheckLine(const DialogueLine& line) const;

		void Execute(const DialogueLine& line);
		void Execute(const DialogueChoices& choices);
		void Execute(const DialogueCommand& command);
		void Execute(const DialogueJump& jump);

		DialogueScript m_Script{};
		std::unordered_map<std::string, DialogueSpeaker> m_Speakers{};
		std::unordered_map<std::string, Stranger> m_Strangers{};
		std::unordered_map<std::string, CommandHandler> m_Commands{};
		TextStyles m_TextStyles{};

		DialogueMemory m_Memory{};

		Bookmark m_Next{};
		Bookmark m_Interrupted{};
		Condition m_IsCommandDone{};

		const DialogueLine* m_pLine{};
		DialogueChoices m_Choices{}; // Only the ones whose condition holds
		std::deque<DialogueRecord> m_History{};
	};
}
