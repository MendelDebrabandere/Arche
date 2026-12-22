#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Component.h"
#include "DialogueScript.h"
#include "DialogueSpeaker.h"
#include "Panel.h"

namespace arche
{
	class BitmapFont;
	class DialogueComponent;

	struct DialogueStyle
	{
		std::shared_ptr<BitmapFont> pFont{};
		PanelStyle Box{};
		PanelStyle Choice{};
		PanelStyle SelectedChoice{};
		SDL_Color NamePlate{};
		SDL_Color Name{};

		// The icons in front of the choices, in a row of squares
		std::shared_ptr<Texture2D> pMarks{};
		std::vector<std::string> MarkNames{};

		// Whose portrait is shown while the player picks an answer
		std::string Chooser{};
	};

	/**
	 * Shows the DialogueComponent of the same object: text that types itself, portraits and choices.
	 * A portrait on the right stands behind the text box, and a portrait on the left stands on top of it.
	 */
	class DialogueBoxComponent final : public Component
	{
	public:
		DialogueBoxComponent() = default;
		~DialogueBoxComponent() override = default;

		DialogueBoxComponent(const DialogueBoxComponent& other) = delete;
		DialogueBoxComponent(DialogueBoxComponent&& other) = delete;
		DialogueBoxComponent& operator=(const DialogueBoxComponent& other) = delete;
		DialogueBoxComponent& operator=(DialogueBoxComponent&& other) = delete;

		void SetStyle(const DialogueStyle& style) { m_Style = style; }

		void Initialize() override;
		void Update() override;
		void Render() const override;

		// Shows the rest of the text, goes on to the next text, or picks the selected choice
		void Confirm();
		void MoveSelection(int amount);

	private:
		// A portrait that slides in while someone is talking
		struct Slot
		{
			std::shared_ptr<DialoguePortrait> pPortrait{};
			int Expression{};
			float Slide{};
		};

		void ShowLine();
		void ShowPortrait(const DialogueSpeaker& speaker, const std::string& expression);

		std::string GetPageText() const;
		bool IsTyping() const;
		bool IsLastPage() const;
		bool IsChoosing() const;

		void RenderPortrait(const Slot& slot) const;
		void RenderBox() const;
		void RenderChoices() const;

		DialogueComponent* m_pDialogue{};
		DialogueStyle m_Style{};

		const DialogueLine* m_pLine{};
		std::vector<std::string> m_TextLines{};
		size_t m_FirstTextLine{};
		float m_TypedCharacters{};
		int m_SelectedChoice{};

		Slot m_LeftSlot{};
		Slot m_RightSlot{};
		float m_BoxSlide{};
	};
}
