#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Tyche/Core/Rect.h"
#include "Tyche/Core/Tween.h"
#include "Tyche/Dialogue/DialogueScript.h"
#include "Tyche/Dialogue/DialogueSpeaker.h"
#include "Tyche/Rendering/Color.h"
#include "Tyche/Rendering/Panel.h"
#include "Tyche/Scene/Component.h"
#include "Tyche/Text/StyledText.h"

namespace tyche
{
	class BitmapFont;
	class DialogueComponent;
	struct TextureStyle;

	struct DialogueStyle
	{
		std::shared_ptr<BitmapFont> pFont{};
		PanelStyle Box{}; // The edge gets the accent color of the speaker
		PanelStyle Choice{};
		PanelStyle SelectedChoice{};
		PanelStyle LockedChoice{};
		Color Name{};
		Color Emphasis{}; // For text between [square brackets]

		// Optional, the icons in front of the choices in a row of squares
		std::shared_ptr<Texture2D> pMarks{};
		std::vector<std::string> MarkNames{};

		// Whose portrait is shown while the player picks an answer
		std::string Chooser{};
	};

	/**
	 * Shows the DialogueComponent of the same object: text that types itself, portraits and choices.
	 * A speaker without a name has no name plate, which suits a narrator.
	 * The portraits stand behind the text box, and whoever is listening is darker and a little lower.
	 * They breathe, move along with every new face, and one makes way for the next on the same side. The choices come in one by one.
	 * Tags in the text can give words a color and make them move, see ParseStyledText.
	 */
	class DialogueBoxComponent final : public Component
	{
	public:
		void SetStyle(const DialogueStyle& style) { m_Style = style; }

		void Initialize() override;
		void Update() override;
		void Render() const override;

		// Shows the rest of the text, goes on to the next text, or picks the selected choice
		void Confirm();
		// To the next choice that isn't locked
		void MoveSelection(int direction);

		// In letters per second
		void SetTypingSpeed(float speed) { m_TypingSpeed = speed; }
		// Turn this off for players who can't read letters that move
		void SetHasMotion(bool hasMotion) { m_HasMotion = hasMotion; }
		// Goes on by itself once there was enough time to read the text
		void SetAutomatic(bool isAutomatic) { m_IsAutomatic = isAutomatic; }

		// Everything has been typed, and the player isn't picking an answer
		bool IsWaiting() const { return m_pLine && !IsTyping() && !IsChoosing(); }
		// The player is picking an answer
		bool IsChoosing() const;

	private:
		// A letter that has its place in the text box
		struct Letter
		{
			char Character{};
			tyche::Color Color{};
			TextMotion Motion{};
			size_t Page{};
			glm::vec2 Position{}; // From the top left of the text
			float TypingTime{}; // When it shows up on its page, counted in letters at the normal speed
		};

		// A portrait that slides in while someone is talking
		struct Slot
		{
			std::shared_ptr<DialoguePortrait> pPortrait{};
			std::shared_ptr<DialoguePortrait> pNext{}; // Comes in once the first one has made way
			int Expression{};
			int NextExpression{};
			float Slide{};
			float Focus{}; // 1 while speaking, 0 while listening
			PortraitMotion Motion{};
			Tween MotionStrength{}; // From 0 to 1
		};

		void ShowLine();
		void LayOutText();
		void ShowPortrait(const DialogueSpeaker& speaker, const std::string& expression);
		void UpdateSlot(Slot& slot) const;
		// This choice, or the first one after it in this direction that isn't locked
		void SelectChoice(int choiceIndex, int direction);

		void ShowPage(size_t page);
		// The typing time at which the whole page is there
		float GetPageEnd() const;
		// How long it takes to read the page
		float GetReadingTime() const;
		bool IsTyping() const;
		// A letter just showed up, so this isn't a silence
		bool IsMouthMoving() const;
		bool IsLastPage() const;
		void PlayVoice(float timeBefore) const;

		const DialogueSpeaker& GetSpeaker() const;
		bool IsSpeaking(const Slot& slot) const;

		// How far a portrait is away from its place
		glm::vec2 GetPortraitOffset(const Slot& slot) const;
		void RenderPortrait(const Slot& slot) const;
		void RenderFace(const Slot& slot, const glm::vec2& position, const TextureStyle& style) const;
		void RenderBox() const;
		void RenderEdge(const Rect& box, const DialogueSpeaker& speaker) const;
		void RenderNamePlate(const Rect& box, const DialogueSpeaker& speaker) const;
		void RenderText(const glm::vec2& position) const;
		void RenderChoices() const;

		DialogueComponent* m_pDialogue{};
		DialogueStyle m_Style{};
		float m_TypingSpeed{ 45.f };
		bool m_HasMotion{ true };

		const DialogueLine* m_pLine{};
		bool m_HasGoneOn{};
		std::vector<Letter> m_Letters{};
		size_t m_Page{};
		float m_TypingTime{};
		float m_WaitingTime{};
		bool m_IsAutomatic{};
		int m_SelectedChoice{};
		bool m_WasChoosing{};
		Tween m_ChoiceSlide{}; // From 1, outside of the screen, to 0
		Tween m_SelectionSlide{}; // How far the selected choice sticks out

		std::string m_ShownName{};
		Tween m_PlateSlide{}; // How far the name is below its place

		Slot m_LeftSlot{};
		Slot m_RightSlot{};
		float m_BoxSlide{};
		Color m_Accent{};
	};
}
