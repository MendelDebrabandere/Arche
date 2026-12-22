#include "DialogueBoxComponent.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "BitmapFont.h"
#include "DialogueComponent.h"
#include "GameObject.h"
#include "Renderer.h"
#include "Texture2D.h"
#include "Timer.h"

using namespace arche;

namespace
{
	constexpr int g_Margin{ 8 };
	constexpr int g_BoxHeight{ 58 };
	constexpr int g_TextMargin{ 12 };
	constexpr int g_LineHeight{ 13 };
	constexpr size_t g_LinesPerPage{ 3 };
	constexpr float g_TypingSpeed{ 45.f };
	constexpr float g_SlideSpeed{ 4.f };

	// Moves fast at first and then slows down
	float EaseOut(float progress)
	{
		return 1.f - std::pow(1.f - progress, 3.f);
	}

	void MoveSlide(float& slide, bool isShown)
	{
		const float step{ g_SlideSpeed * Time::GetInstance().GetDelta() };
		slide = std::clamp(slide + (isShown ? step : -step), 0.f, 1.f);
	}

	// Switches between 0 and 1
	int Alternate(float interval)
	{
		return static_cast<int>(Time::GetInstance().GetTotal() / interval) % 2;
	}

	float GetReadingTime(const std::string& text)
	{
		return 1.f + 0.03f * static_cast<float>(text.size());
	}
}

void DialogueBoxComponent::Initialize()
{
	m_pDialogue = m_pOwner->GetComponent<DialogueComponent>();
	if (!m_pDialogue)
		throw std::runtime_error("A DialogueBoxComponent needs a DialogueComponent on the same object");
}

void DialogueBoxComponent::Update()
{
	if (m_pLine != m_pDialogue->GetLine())
	{
		m_pLine = m_pDialogue->GetLine();
		if (m_pLine) ShowLine();
	}

	if (m_pLine && m_BoxSlide >= 1.f)
		m_TypedCharacters += g_TypingSpeed * Time::GetInstance().GetDelta();

	if (IsWaiting())
	{
		m_WaitingTime += Time::GetInstance().GetDelta();
		if (m_IsAutomatic && m_WaitingTime > GetReadingTime(GetPageText()))
			Confirm();
	}

	if (IsChoosing() && !m_Style.Chooser.empty())
		ShowPortrait(m_pDialogue->GetSpeaker(m_Style.Chooser), {});

	MoveSlide(m_BoxSlide, m_pLine);
	for (Slot* pSlot : { &m_LeftSlot, &m_RightSlot })
	{
		MoveSlide(pSlot->Slide, m_pLine && pSlot->pPortrait);
		if (pSlot->Slide <= 0.f)
			*pSlot = {};
	}
}

void DialogueBoxComponent::ShowLine()
{
	const auto& renderer{ Renderer::GetInstance() };
	m_TextLines = m_Style.pFont->Wrap(m_pLine->Text, renderer.GetResolution().x - (g_Margin + g_TextMargin) * 2);
	m_FirstTextLine = 0;
	m_TypedCharacters = 0.f;
	m_WaitingTime = 0.f;
	m_SelectedChoice = 0;

	ShowPortrait(m_pDialogue->GetSpeaker(m_pLine->Speaker), m_pLine->Expression);
}

void DialogueBoxComponent::ShowPortrait(const DialogueSpeaker& speaker, const std::string& expression)
{
	const auto& pPortrait{ speaker.pPortrait };
	if (!pPortrait) return;

	Slot& slot{ pPortrait->IsOnLeft ? m_LeftSlot : m_RightSlot };
	if (slot.pPortrait != pPortrait)
	{
		slot.pPortrait = pPortrait;
		slot.Expression = 0;
	}

	if (expression.empty()) return;

	const auto it{ std::ranges::find(pPortrait->Expressions, expression) };
	if (it == pPortrait->Expressions.end())
		throw std::runtime_error(speaker.Name + " has no expression called \"" + expression + "\"");
	slot.Expression = static_cast<int>(it - pPortrait->Expressions.begin());
}

void DialogueBoxComponent::Confirm()
{
	if (!m_pLine) return;

	if (IsTyping())
	{
		m_TypedCharacters = static_cast<float>(GetPageText().size());
	}
	else if (!IsLastPage())
	{
		m_FirstTextLine += g_LinesPerPage;
		m_TypedCharacters = 0.f;
		m_WaitingTime = 0.f;
	}
	else if (IsChoosing())
	{
		m_pDialogue->Choose(m_SelectedChoice);
	}
	else
	{
		m_pDialogue->Continue();
	}
}

void DialogueBoxComponent::MoveSelection(int amount)
{
	if (!IsChoosing()) return;

	const int choiceCount{ static_cast<int>(m_pDialogue->GetChoices()->size()) };
	m_SelectedChoice = (m_SelectedChoice + amount + choiceCount) % choiceCount;
}

std::string DialogueBoxComponent::GetPageText() const
{
	std::string text{};
	const size_t end{ std::min(m_FirstTextLine + g_LinesPerPage, m_TextLines.size()) };
	for (size_t i{ m_FirstTextLine }; i < end; ++i)
	{
		text += m_TextLines[i] + '\n';
	}
	return text;
}

size_t DialogueBoxComponent::GetTypedCount() const
{
	return std::min(static_cast<size_t>(m_TypedCharacters), GetPageText().size());
}

bool DialogueBoxComponent::IsTyping() const
{
	return GetTypedCount() < GetPageText().size();
}

bool DialogueBoxComponent::IsLastPage() const
{
	return m_FirstTextLine + g_LinesPerPage >= m_TextLines.size();
}

bool DialogueBoxComponent::IsChoosing() const
{
	return m_pLine && m_pDialogue->GetChoices() && IsLastPage() && !IsTyping();
}

void DialogueBoxComponent::Render() const
{
	if (m_BoxSlide <= 0.f) return;

	// Darken the world behind a big portrait
	const auto& renderer{ Renderer::GetInstance() };
	const glm::ivec2& screen{ renderer.GetResolution() };
	constexpr float darkness{ 0.55f };
	renderer.RenderRect({ 0, 0, screen.x, screen.y }, { 20, 10, 48, static_cast<Uint8>(255.f * darkness * m_RightSlot.Slide) });

	RenderPortrait(m_RightSlot);
	RenderPortrait(m_LeftSlot);
	RenderBox();

	if (IsChoosing())
		RenderChoices();
}

void DialogueBoxComponent::RenderPortrait(const Slot& slot) const
{
	if (!slot.pPortrait) return;
	const DialoguePortrait& portrait{ *slot.pPortrait };

	constexpr int columnCount{ 3 };
	const glm::ivec2 sheetSize{ portrait.pFaces->GetSize() };
	const glm::ivec2 faceSize{ sheetSize.x / columnCount, sheetSize.y / static_cast<int>(portrait.Expressions.size()) };
	const glm::ivec2 size{ portrait.pBody ? glm::ivec2{ portrait.pBody->GetSize() } : faceSize };

	const glm::ivec2& screen{ Renderer::GetInstance().GetResolution() };
	const float hidden{ static_cast<float>(size.x) * (1.f - EaseOut(slot.Slide)) };
	const glm::vec2 position{ portrait.IsOnLeft ? static_cast<float>(g_Margin) - hidden : static_cast<float>(screen.x - size.x) + hidden,
							portrait.IsOnLeft ? screen.y - g_Margin - g_BoxHeight - size.y : screen.y - size.y };

	const DialogueSpeaker* pSpeaker{ m_pLine ? &m_pDialogue->GetSpeaker(m_pLine->Speaker) : nullptr };
	const bool isSpeaking{ pSpeaker && pSpeaker->pPortrait == slot.pPortrait };

	const Texture2D* pFaces{ portrait.pFaces.get() };
	int column{};
	constexpr float blinkInterval{ 3.5f };
	constexpr float blinkDuration{ 0.13f };
	constexpr float talkInterval{ 0.08f };
	if (portrait.CanBlink && std::fmod(Time::GetInstance().GetTotal(), blinkInterval) < blinkDuration)
		column = 2;
	else if (isSpeaking && !pSpeaker->IsThinking && IsTyping())
	{
		// Rest, half open, open, half open
		const int step{ static_cast<int>(Time::GetInstance().GetTotal() / talkInterval) % 4 };
		if (step % 2 == 1 && portrait.pHalfOpenFaces)
			pFaces = portrait.pHalfOpenFaces.get();
		else
			column = step / 2;
	}

	// Dim whoever is listening
	const Uint8 brightness{ static_cast<Uint8>(isSpeaking || IsChoosing() || !m_pLine ? 255 : 150) };
	const auto render = [brightness](const Texture2D& texture, const glm::vec2& topLeft, const SDL_Rect& source)
		{
			SDL_SetTextureColorMod(texture.GetSDLTexture(), brightness, brightness, brightness);
			Renderer::GetInstance().RenderTexture(texture, topLeft.x, topLeft.y, static_cast<float>(source.w), static_cast<float>(source.h), &source);
		};

	if (portrait.pBody)
		render(*portrait.pBody, position, { 0, 0, size.x, size.y });
	render(*pFaces, position + glm::vec2{ portrait.FacePosition },
		{ column * faceSize.x, slot.Expression * faceSize.y, faceSize.x, faceSize.y });
}

void DialogueBoxComponent::RenderBox() const
{
	const auto& renderer{ Renderer::GetInstance() };
	const BitmapFont& font{ *m_Style.pFont };
	const glm::ivec2& screen{ renderer.GetResolution() };

	const int visibleHeight{ static_cast<int>(static_cast<float>(g_BoxHeight + g_Margin) * EaseOut(m_BoxSlide)) };
	const SDL_Rect box{ g_Margin, screen.y - visibleHeight, screen.x - g_Margin * 2, g_BoxHeight };
	RenderPanel(box, m_Style.Box);

	if (!m_pLine) return;
	const DialogueSpeaker& speaker{ m_pDialogue->GetSpeaker(m_pLine->Speaker) };

	// The name overlaps the top of the box
	if (!speaker.Name.empty())
	{
		const SDL_Rect plate{ box.x + g_Margin, box.y - 8, font.GetWidth(speaker.Name) + 16, 15 };
		renderer.RenderRect(plate, m_Style.Box.Outline);
		renderer.RenderRect({ plate.x + 1, plate.y + 1, plate.w - 2, plate.h - 2 }, m_Style.NamePlate);
		font.Render(speaker.Name, { plate.x + 8, plate.y + 4 }, m_Style.Name);
	}

	RenderText({ box.x + g_TextMargin, box.y + 14 }, speaker.TextColor);

	// A small arrow that asks to go on
	if (!IsTyping() && !IsChoosing())
	{
		constexpr int arrowHeight{ 4 };
		const int arrowY{ box.y + box.h - 12 + Alternate(0.5f) };
		for (int row{}; row < arrowHeight; ++row)
		{
			renderer.RenderRect({ box.x + box.w - 17 + row, arrowY + row, (arrowHeight - row) * 2 - 1, 1 }, m_Style.NamePlate);
		}
	}
}

void DialogueBoxComponent::RenderText(glm::vec2 position, const SDL_Color& color) const
{
	// Brackets that opened on an earlier page still count
	bool isEmphasized{};
	for (size_t i{}; i < m_FirstTextLine; ++i)
	{
		for (const char character : m_TextLines[i])
			isEmphasized = character == '[' || (isEmphasized && character != ']');
	}

	const float left{ position.x };
	const std::string text{ GetPageText().substr(0, GetTypedCount()) };
	for (const char character : text)
	{
		if (character == '\n')
		{
			position = { left, position.y + static_cast<float>(g_LineHeight) };
			continue;
		}

		isEmphasized = isEmphasized || character == '[';
		const std::string letter{ character };
		m_Style.pFont->Render(letter, position, isEmphasized ? m_Style.Emphasis : color);
		position.x += static_cast<float>(m_Style.pFont->GetWidth(letter));
		isEmphasized = isEmphasized && character != ']';
	}
}

void DialogueBoxComponent::RenderChoices() const
{
	constexpr int left{ 148 };
	constexpr int rowHeight{ 22 };
	constexpr int panelHeight{ 19 };
	const BitmapFont& font{ *m_Style.pFont };
	const DialogueChoices& choices{ *m_pDialogue->GetChoices() };

	const int markSize{ static_cast<int>(m_Style.pMarks->GetSize().y) };
	int textWidth{};
	for (const DialogueChoice& choice : choices)
	{
		textWidth = std::max(textWidth, font.GetWidth(choice.Text));
	}

	const int choiceCount{ static_cast<int>(choices.size()) };
	const int bottom{ Renderer::GetInstance().GetResolution().y - g_Margin - g_BoxHeight - g_Margin };
	for (int i{}; i < choiceCount; ++i)
	{
		const DialogueChoice& choice{ choices[i] };
		const bool isSelected{ i == m_SelectedChoice };
		const PanelStyle& style{ isSelected ? m_Style.SelectedChoice : m_Style.Choice };

		const SDL_Rect panel{ left + (isSelected ? 6 : 0), bottom - (choiceCount - i) * rowHeight, textWidth + markSize + 20, panelHeight };
		RenderPanel(panel, style);

		const auto it{ std::ranges::find(m_Style.MarkNames, choice.Mark) };
		if (it != m_Style.MarkNames.end())
		{
			const SDL_Rect source{ static_cast<int>(it - m_Style.MarkNames.begin()) * markSize, 0, markSize, markSize };
			Renderer::GetInstance().RenderTexture(*m_Style.pMarks, static_cast<float>(panel.x + 6), static_cast<float>(panel.y + 4),
				static_cast<float>(markSize), static_cast<float>(markSize), &source);
		}
		font.Render(choice.Text, { panel.x + markSize + 12, panel.y + 6 }, style.Text);
	}
}
