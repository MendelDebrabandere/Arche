#include "Tyche/Dialogue/DialogueBoxComponent.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <glm/common.hpp>

#include "Tyche/Core/ServiceLocator.h"
#include "Tyche/Core/Timer.h"
#include "Tyche/Dialogue/DialogueComponent.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Rendering/Texture2D.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Sound/SoundSystem.h"
#include "Tyche/Text/BitmapFont.h"

using namespace tyche;

namespace
{
	constexpr int g_Margin{ 8 };
	constexpr int g_BoxHeight{ 58 };
	constexpr int g_TextMargin{ 12 };
	constexpr int g_LineHeight{ 13 };
	constexpr size_t g_LinesPerPage{ 3 };
	constexpr float g_SlideSpeed{ 4.f };
	constexpr float g_FocusSpeed{ 6.f };

	// Silences in the text, in letters that could have been typed in that time
	constexpr float g_ShortPause{ 5.f };
	constexpr float g_SentencePause{ 10.f };
	constexpr float g_LongPause{ 28.f };

	constexpr int g_FaceColumns{ 3 };

	glm::ivec2 GetFaceSize(const DialoguePortrait& portrait)
	{
		const glm::ivec2 sheetSize{ portrait.pFaces->GetSize() };
		return { sheetSize.x / g_FaceColumns, sheetSize.y / static_cast<int>(portrait.Expressions.size()) };
	}

	// Moves a value between 0 and 1
	void MoveTowards(float& value, bool isGoingUp, float speed)
	{
		const float step{ speed * Time::GetInstance().GetDelta() };
		value = std::clamp(value + (isGoingUp ? step : -step), 0.f, 1.f);
	}

	// Switches between 0 and 1
	int Alternate(float interval)
	{
		return static_cast<int>(Time::GetInstance().GetTotal() / interval) % 2;
	}

	// How long to wait after this letter before the next one is typed
	float GetPauseAfter(char character)
	{
		switch (character)
		{
		case ',':
		case ';':
		case ':':
			return g_ShortPause;
		case '.':
		case '!':
		case '?':
			return g_SentencePause;
		default:
			return 0.f;
		}
	}

	// A number from 0 to 99 that looks random, and stays the same for the same input
	int GetNoise(int seed, int otherSeed)
	{
		const unsigned int mixed{ static_cast<unsigned int>(seed) * 73856093u ^ static_cast<unsigned int>(otherSeed) * 19349663u };
		return static_cast<int>((mixed ^ mixed >> 13) % 100u);
	}

	// A part of time, which has another number every interval
	int GetTick(float interval)
	{
		return static_cast<int>(Time::GetInstance().GetTotal() / interval);
	}

	// How far a letter is away from its place. The age is how long it has been there, in seconds.
	glm::vec2 GetMotionOffset(TextMotion motion, int index, float age)
	{
		const float time{ Time::GetInstance().GetTotal() };
		switch (motion)
		{
		case TextMotion::Shake:
		{
			const int tick{ GetTick(0.05f) };
			return { static_cast<float>(GetNoise(tick, index) % 3 - 1), static_cast<float>(GetNoise(index, tick + 7) % 3 - 1) };
		}
		case TextMotion::Wave:
			return { 0.f, std::round(std::sin(time * 6.f - static_cast<float>(index) * 0.7f) * 2.f) };
		case TextMotion::Bounce:
		{
			constexpr float duration{ 0.3f };
			constexpr float height{ 7.f };
			const float progress{ std::min(age / duration, 1.f) };
			return { 0.f, -std::round(height * GetEased(Ease::Hop, progress)) };
		}
		default:
			return {};
		}
	}

	// A flickering letter is another one for a moment
	char GetShownCharacter(char character, TextMotion motion, int index)
	{
		constexpr int flickerChance{ 6 };
		const int noise{ GetNoise(GetTick(0.07f), index) };
		if (motion != TextMotion::Flicker || character == ' ' || noise >= flickerChance)
			return character;

		const std::string others{ "#%&/01<>=+" };
		return others[static_cast<size_t>(index + GetTick(0.07f)) % others.size()];
	}

	Color WithAlpha(const Color& color, std::uint8_t alpha)
	{
		return { color.r, color.g, color.b, alpha };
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
	// After going on, the next line can be the same one again
	if (m_HasGoneOn || m_pLine != m_pDialogue->GetLine())
	{
		m_HasGoneOn = false;
		m_pLine = m_pDialogue->GetLine();
		if (m_pLine) ShowLine();
	}

	if (m_pLine && m_BoxSlide >= 1.f)
	{
		const float timeBefore{ m_TypingTime };
		m_TypingTime += m_TypingSpeed * Time::GetInstance().GetDelta();
		PlayVoice(timeBefore);
	}

	if (IsWaiting())
	{
		m_WaitingTime += Time::GetInstance().GetDelta();
		if (m_IsAutomatic && m_WaitingTime > GetReadingTime())
			Confirm();
	}

	if (IsChoosing() && !m_Style.Chooser.empty())
		ShowPortrait(m_pDialogue->GetSpeaker(m_Style.Chooser), {});

	if (IsChoosing() && !m_WasChoosing)
		m_ChoiceSlide.Start(1.f, 0.f, 0.25f);
	m_WasChoosing = IsChoosing();
	m_ChoiceSlide.Update(Time::GetInstance().GetDelta());
	m_SelectionSlide.Update(Time::GetInstance().GetDelta());

	MoveTowards(m_BoxSlide, m_pLine, g_SlideSpeed);
	m_PlateSlide.Update(Time::GetInstance().GetDelta());
	UpdateSlot(m_LeftSlot);
	UpdateSlot(m_RightSlot);
}

void DialogueBoxComponent::UpdateSlot(Slot& slot) const
{
	constexpr float makeWaySpeed{ 7.f };
	const bool isMakingWay{ slot.pNext != nullptr };
	MoveTowards(slot.Slide, m_pLine && slot.pPortrait && !isMakingWay, isMakingWay ? makeWaySpeed : g_SlideSpeed);
	MoveTowards(slot.Focus, IsSpeaking(slot) || IsChoosing(), g_FocusSpeed);
	slot.MotionStrength.Update(Time::GetInstance().GetDelta());
	if (slot.Slide > 0.f) return;

	// Nobody is there now, or the next one comes in
	const auto pNext{ m_pLine ? slot.pNext : nullptr };
	const int expression{ slot.NextExpression };
	slot = {};
	slot.pPortrait = pNext;
	slot.Expression = expression;
}

void DialogueBoxComponent::ShowLine()
{
	LayOutText();
	ShowPage(0);
	SelectChoice(0, 1);
	m_Accent = GetSpeaker().Accent;

	const std::string& name{ m_pDialogue->GetName(m_pLine->Speaker) };
	if (name != m_ShownName)
		m_PlateSlide.Start(9.f, 0.f, 0.25f, Ease::Pop);
	m_ShownName = name;

	ShowPortrait(GetSpeaker(), m_pLine->Expression);
}

void DialogueBoxComponent::LayOutText()
{
	const std::vector<StyledLetter> styledLetters{ ParseStyledText(m_pLine->Text, m_pDialogue->GetTextStyles()) };
	std::string text{};
	for (const StyledLetter& letter : styledLetters)
	{
		text += letter.Character;
	}

	const BitmapFont& font{ *m_Style.pFont };
	const int maxWidth{ Renderer::GetInstance().GetResolution().x - (g_Margin + g_TextMargin) * 2 };
	const std::vector<std::string> lines{ font.Wrap(text, maxWidth) };

	m_Letters.clear();
	auto itStyled{ styledLetters.begin() };
	bool isEmphasized{};
	float typingTime{};
	for (size_t i{}; i < lines.size(); ++i)
	{
		const size_t row{ i % g_LinesPerPage };
		if (row == 0)
			typingTime = 0.f;

		glm::vec2 position{ 0, static_cast<int>(row) * g_LineHeight };
		for (const char character : lines[i])
		{
			// The lines have the same letters as the text, but not all of its spaces
			if (character == ' ')
			{
				if (!m_Letters.empty())
					typingTime += GetPauseAfter(m_Letters.back().Character);
				position.x += static_cast<float>(font.GetWidth(" "));
				continue;
			}
			itStyled = std::find_if(itStyled, styledLetters.end(), [](const StyledLetter& letter) { return letter.Character != ' '; });
			const TextStyle& style{ itStyled->Style };

			isEmphasized = isEmphasized || character == '[';
			if (itStyled->HasPause)
				typingTime += g_LongPause;

			const Color color{ isEmphasized ? m_Style.Emphasis : style.Color.value_or(GetSpeaker().TextColor) };
			m_Letters.push_back({ character, color, style.Motion, i / g_LinesPerPage, position, typingTime });

			typingTime += 1.f / style.Speed;
			position.x += static_cast<float>(font.GetWidth({ character }));
			isEmphasized = isEmphasized && character != ']';
			++itStyled;
		}
	}
}

void DialogueBoxComponent::ShowPage(size_t page)
{
	m_Page = page;
	m_TypingTime = 0.f;
	m_WaitingTime = 0.f;
}

void DialogueBoxComponent::ShowPortrait(const DialogueSpeaker& speaker, const std::string& expression)
{
	const auto& pPortrait{ speaker.pPortrait };
	if (!pPortrait) return;

	Slot& slot{ pPortrait->IsOnLeft ? m_LeftSlot : m_RightSlot };
	if (slot.pPortrait == pPortrait)
	{
		slot.pNext = nullptr;
	}
	else if (!slot.pPortrait || !Tween::HasMotion())
	{
		slot.pPortrait = pPortrait;
		slot.pNext = nullptr;
		slot.Expression = 0;
	}
	else if (slot.pNext != pPortrait)
	{
		slot.pNext = pPortrait;
		slot.NextExpression = 0;
	}

	if (expression.empty()) return;

	const auto it{ std::ranges::find(pPortrait->Expressions, expression) };
	if (it == pPortrait->Expressions.end())
		throw std::runtime_error(speaker.Name + " has no expression called \"" + expression + "\"");

	const int newExpression{ static_cast<int>(it - pPortrait->Expressions.begin()) };
	if (slot.pNext)
	{
		slot.NextExpression = newExpression;
		return;
	}

	if (slot.Expression != newExpression && slot.Slide > 0.f)
	{
		const auto itMotion{ pPortrait->Motions.find(expression) };
		slot.Motion = itMotion == pPortrait->Motions.end() ? PortraitMotion::Hop : itMotion->second;
		const float seconds{ slot.Motion == PortraitMotion::Sink ? 0.9f : slot.Motion == PortraitMotion::Shake ? 0.4f : 0.25f };
		slot.MotionStrength.Start(0.f, 1.f, seconds, Ease::Hop);
	}
	slot.Expression = newExpression;
}

void DialogueBoxComponent::Confirm()
{
	if (!m_pLine) return;

	if (IsTyping())
	{
		m_TypingTime = GetPageEnd();
	}
	else if (!IsLastPage())
	{
		ShowPage(m_Page + 1);
	}
	else if (IsChoosing())
	{
		m_pDialogue->Choose(m_SelectedChoice, m_Style.Chooser);
		m_HasGoneOn = true;
	}
	else
	{
		m_pDialogue->Continue();
		m_HasGoneOn = true;
	}
}

void DialogueBoxComponent::MoveSelection(int direction)
{
	if (IsChoosing())
		SelectChoice(m_SelectedChoice + direction, direction);
}

void DialogueBoxComponent::SelectChoice(int choiceIndex, int direction)
{
	const auto pChoices{ m_pDialogue->GetChoices() };
	const int choiceCount{ pChoices ? static_cast<int>(pChoices->size()) : 0 };
	m_SelectionSlide.Start(0.f, 6.f, 0.15f, Ease::Pop);
	for (int i{}; i < choiceCount; ++i)
	{
		m_SelectedChoice = (choiceIndex + i * direction + choiceCount) % choiceCount;
		if (!(*pChoices)[m_SelectedChoice].IsLocked()) return;
	}
}

float DialogueBoxComponent::GetPageEnd() const
{
	const auto it{ std::ranges::find(m_Letters.rbegin(), m_Letters.rend(), m_Page, &Letter::Page) };
	return it == m_Letters.rend() ? 0.f : it->TypingTime;
}

float DialogueBoxComponent::GetReadingTime() const
{
	return 1.f + 0.035f * static_cast<float>(std::ranges::count(m_Letters, m_Page, &Letter::Page));
}

bool DialogueBoxComponent::IsTyping() const
{
	return m_TypingTime < GetPageEnd();
}

bool DialogueBoxComponent::IsMouthMoving() const
{
	constexpr float talkingTime{ 4.f };
	return IsTyping() && std::ranges::any_of(m_Letters, [this](const Letter& letter)
		{
			return letter.Page == m_Page && letter.TypingTime <= m_TypingTime && letter.TypingTime > m_TypingTime - talkingTime;
		});
}

bool DialogueBoxComponent::IsLastPage() const
{
	return m_Letters.empty() || m_Page == m_Letters.back().Page;
}

bool DialogueBoxComponent::IsChoosing() const
{
	return m_pLine && m_pDialogue->GetChoices() && IsLastPage() && !IsTyping();
}

const DialogueSpeaker& DialogueBoxComponent::GetSpeaker() const
{
	return m_pDialogue->GetSpeaker(m_pLine->Speaker);
}

bool DialogueBoxComponent::IsSpeaking(const Slot& slot) const
{
	return m_pLine && slot.pPortrait && GetSpeaker().pPortrait == slot.pPortrait;
}

void DialogueBoxComponent::PlayVoice(float timeBefore) const
{
	const DialogueVoice& voice{ GetSpeaker().Voice };
	if (voice.Files.empty()) return;

	// A little from the side of the portrait
	constexpr float pan{ 0.2f };
	const auto& pPortrait{ GetSpeaker().pPortrait };
	const SoundDetails details{ .Pan = !pPortrait ? 0.f : pPortrait->IsOnLeft ? -pan : pan };

	constexpr size_t lettersPerSound{ 4 };
	for (size_t i{}; i < m_Letters.size(); i += lettersPerSound)
	{
		const Letter& letter{ m_Letters[i] };
		const bool isNew{ letter.Page == m_Page && letter.TypingTime >= timeBefore && letter.TypingTime < m_TypingTime };
		if (!isNew || !std::isalnum(static_cast<unsigned char>(letter.Character))) continue;

		const std::string& file{ voice.Files[static_cast<size_t>(std::tolower(letter.Character)) % voice.Files.size()] };
		ServiceLocator::GetSoundSystem().PlaySound(SoundGroup::Voices, file, voice.Volume, details);
	}
}

void DialogueBoxComponent::Render() const
{
	if (m_BoxSlide <= 0.f) return;

	// Darken the world behind a big portrait
	const auto& renderer{ Renderer::GetInstance() };
	const glm::ivec2& screen{ renderer.GetResolution() };
	constexpr float darkness{ 0.55f };
	renderer.RenderRect({ 0, 0, screen.x, screen.y }, { 20, 10, 48, static_cast<std::uint8_t>(255.f * darkness * std::max(m_LeftSlot.Slide, m_RightSlot.Slide)) });

	RenderPortrait(m_RightSlot);
	RenderPortrait(m_LeftSlot);
	RenderBox();

	if (IsChoosing())
		RenderChoices();
}

glm::vec2 DialogueBoxComponent::GetPortraitOffset(const Slot& slot) const
{
	const float time{ Time::GetInstance().GetTotal() };
	constexpr float listeningDepth{ 5.f };
	glm::vec2 offset{ 0.f, listeningDepth * (1.f - GetEased(Ease::Out, slot.Focus)) };

	// Breathes, and never at the same time as the one on the other side
	constexpr float breathSpeed{ 2.2f };
	if (Tween::HasMotion() && std::sin(time * breathSpeed + (slot.pPortrait->IsOnLeft ? 0.f : 2.f)) > 0.f)
		offset.y += 1.f;

	const float strength{ slot.MotionStrength.Get() };
	switch (slot.Motion)
	{
	case PortraitMotion::Shake:
		offset.x += 3.f * strength * std::sin(time * 55.f);
		break;
	case PortraitMotion::Sink:
		offset.y += 6.f * strength;
		break;
	default:
		offset.y -= 6.f * strength;
		break;
	}
	return glm::round(offset);
}

void DialogueBoxComponent::RenderPortrait(const Slot& slot) const
{
	if (!slot.pPortrait) return;
	const DialoguePortrait& portrait{ *slot.pPortrait };

	const glm::ivec2 size{ portrait.pBody ? glm::ivec2{ portrait.pBody->GetSize() } : GetFaceSize(portrait) };

	const glm::ivec2& screen{ Renderer::GetInstance().GetResolution() };
	const float hidden{ static_cast<float>(size.x) * (1.f - GetEased(Ease::Out, slot.Slide)) };
	const float focus{ GetEased(Ease::Out, slot.Focus) };
	const glm::vec2 position{ glm::vec2{ portrait.IsOnLeft ? -hidden : static_cast<float>(screen.x - size.x) + hidden, screen.y - size.y }
							+ GetPortraitOffset(slot) };

	// Dim whoever is listening
	constexpr float listeningBrightness{ 140.f };
	const std::uint8_t brightness{ static_cast<std::uint8_t>(std::lerp(listeningBrightness, 255.f, focus)) };
	const TextureStyle style{ .Tint = { brightness, brightness, brightness, 255 } };
	if (portrait.pBody)
		Renderer::GetInstance().RenderTexture(*portrait.pBody, position, style);
	if (portrait.pFaces)
		RenderFace(slot, position + glm::vec2{ portrait.FacePosition }, style);
}

void DialogueBoxComponent::RenderFace(const Slot& slot, const glm::vec2& position, const TextureStyle& style) const
{
	const DialoguePortrait& portrait{ *slot.pPortrait };
	const Texture2D* pFaces{ portrait.pFaces.get() };
	int column{};
	constexpr float blinkInterval{ 3.5f };
	constexpr float blinkDuration{ 0.13f };
	constexpr float talkInterval{ 0.08f };
	if (portrait.CanBlink && std::fmod(Time::GetInstance().GetTotal(), blinkInterval) < blinkDuration)
		column = 2;
	else if (IsSpeaking(slot) && !GetSpeaker().IsThinking && IsMouthMoving())
	{
		// Rest, half open, open, half open
		const int step{ static_cast<int>(Time::GetInstance().GetTotal() / talkInterval) % 4 };
		if (step % 2 == 1 && portrait.pHalfOpenFaces)
			pFaces = portrait.pHalfOpenFaces.get();
		else
			column = step / 2;
	}

	const glm::ivec2 size{ GetFaceSize(portrait) };
	const Rect face{ column * size.x, slot.Expression * size.y, size.x, size.y };
	Renderer::GetInstance().RenderTexture(*pFaces, position, face, style);
}

void DialogueBoxComponent::RenderBox() const
{
	const auto& renderer{ Renderer::GetInstance() };
	const glm::ivec2& screen{ renderer.GetResolution() };

	const int visibleHeight{ static_cast<int>(static_cast<float>(g_BoxHeight + g_Margin) * GetEased(Ease::Out, m_BoxSlide)) };
	const Rect box{ g_Margin, screen.y - visibleHeight, screen.x - g_Margin * 2, g_BoxHeight };

	PanelStyle panel{ m_Style.Box };
	panel.Border = m_Accent;
	renderer.RenderRect({ box.x + 3, box.y + 3, box.w, box.h }, { 0, 0, 0, 90 });
	RenderPanel(box, panel);

	// Dots in the color of the speaker, which get weaker towards the left
	constexpr int dotSpacing{ 5 };
	constexpr int dotColumns{ 36 };
	for (int column{}; column < dotColumns; ++column)
	{
		const std::uint8_t alpha{ static_cast<std::uint8_t>(46 * (dotColumns - column) / dotColumns) };
		for (int y{ box.y + 6 + column % 2 * 2 }; y < box.y + box.h - 5; y += dotSpacing)
			renderer.RenderRect({ box.x + box.w - 7 - column * dotSpacing, y, 2, 2 }, WithAlpha(m_Accent, alpha));
	}

	if (!m_pLine) return;
	const DialogueSpeaker& speaker{ GetSpeaker() };

	RenderEdge(box, speaker);
	if (!m_pDialogue->GetName(m_pLine->Speaker).empty())
		RenderNamePlate(box, speaker);
	RenderText({ box.x + g_TextMargin, box.y + 14 });

	// A small arrow that asks to go on
	if (!IsTyping() && !IsChoosing())
	{
		constexpr int arrowHeight{ 4 };
		const int arrowY{ box.y + box.h - 12 + Alternate(0.5f) };
		for (int row{}; row < arrowHeight; ++row)
		{
			renderer.RenderRect({ box.x + box.w - 17 + row, arrowY + row, (arrowHeight - row) * 2 - 1, 1 }, speaker.Accent);
		}
	}
}

void DialogueBoxComponent::RenderEdge(const Rect& box, const DialogueSpeaker& speaker) const
{
	const auto& renderer{ Renderer::GetInstance() };
	if (!speaker.IsThinking)
	{
		// A second line on top, which makes the edge a little heavier there
		renderer.RenderRect({ box.x + 3, box.y + 3, box.w - 6, 1 }, WithAlpha(speaker.Accent, 110));
		return;
	}

	// Gaps that move along the edge, because a thought is less solid than a voice
	constexpr int gapSpacing{ 10 };
	constexpr int gapSize{ 4 };
	const int offset{ GetTick(0.12f) % gapSpacing };
	for (int x{ box.x + 2 + offset }; x < box.x + box.w - 2 - gapSize; x += gapSpacing)
	{
		renderer.RenderRect({ x, box.y + 1, gapSize, 1 }, m_Style.Box.Outline);
		renderer.RenderRect({ box.x * 2 + box.w - x - gapSize, box.y + box.h - 2, gapSize, 1 }, m_Style.Box.Outline);
	}
}

void DialogueBoxComponent::RenderNamePlate(const Rect& box, const DialogueSpeaker& speaker) const
{
	// The name overlaps the top of the box, on the side of whoever has it
	constexpr int height{ 15 };
	const BitmapFont& font{ *m_Style.pFont };
	const std::string& name{ m_pDialogue->GetName(m_pLine->Speaker) };
	const int width{ font.GetWidth(name) + 16 };
	const bool isOnRight{ speaker.pPortrait && !speaker.pPortrait->IsOnLeft };
	const int x{ isOnRight ? box.x + box.w - g_Margin - width - height / 3 : box.x + g_Margin };

	const Rect plate{ x, box.y - 9 + static_cast<int>(std::round(m_PlateSlide.Get())), width, height };
	RenderSlantedRect({ plate.x - 1, plate.y - 1, plate.w + 2, plate.h + 2 }, m_Style.Box.Outline);
	RenderSlantedRect(plate, speaker.Accent);
	font.Render(name, { plate.x + 10, plate.y + 4 }, m_Style.Name);
}

void DialogueBoxComponent::RenderText(const glm::vec2& position) const
{
	for (size_t i{}; i < m_Letters.size(); ++i)
	{
		const Letter& letter{ m_Letters[i] };
		if (letter.Page != m_Page || letter.TypingTime > m_TypingTime) continue;

		const int index{ static_cast<int>(i) };
		const float age{ (m_TypingTime - letter.TypingTime) / m_TypingSpeed };
		const TextMotion motion{ m_HasMotion ? letter.Motion : TextMotion::None };
		const char character{ GetShownCharacter(letter.Character, motion, index) };
		m_Style.pFont->Render({ character }, position + letter.Position + GetMotionOffset(motion, index, age), letter.Color);
	}
}

void DialogueBoxComponent::RenderChoices() const
{
	constexpr int rowHeight{ 22 };
	constexpr int panelHeight{ 19 };
	const BitmapFont& font{ *m_Style.pFont };
	const DialogueChoices& choices{ *m_pDialogue->GetChoices() };

	const int markSize{ m_Style.pMarks ? static_cast<int>(m_Style.pMarks->GetSize().y) : 0 };
	int textWidth{};
	for (const DialogueChoice& choice : choices)
	{
		textWidth = std::max(textWidth, font.GetWidth(choice.Text));
	}

	const glm::ivec2& screen{ Renderer::GetInstance().GetResolution() };
	const int choiceCount{ static_cast<int>(choices.size()) };
	const int width{ textWidth + markSize + 20 };
	const int left{ (screen.x - width) / 2 };
	const int bottom{ screen.y - g_Margin - g_BoxHeight - g_Margin * 2 };
	for (int i{}; i < choiceCount; ++i)
	{
		const DialogueChoice& choice{ choices[i] };
		const bool isSelected{ i == m_SelectedChoice };
		const PanelStyle& style{ choice.IsLocked() ? m_Style.LockedChoice : isSelected ? m_Style.SelectedChoice : m_Style.Choice };

		constexpr float delay{ 0.05f };
		const float hidden{ m_ChoiceSlide.Get(delay * static_cast<float>(i)) * static_cast<float>(screen.x - left) };
		const float selected{ isSelected ? m_SelectionSlide.Get() : 0.f };
		const Rect panel{ left + static_cast<int>(std::round(hidden + selected)), bottom - (choiceCount - i) * rowHeight, width, panelHeight };
		RenderPanel(panel, style);

		const auto it{ std::ranges::find(m_Style.MarkNames, choice.Mark) };
		if (it != m_Style.MarkNames.end())
		{
			const Rect source{ static_cast<int>(it - m_Style.MarkNames.begin()) * markSize, 0, markSize, markSize };
			const std::uint8_t alpha{ static_cast<std::uint8_t>(choice.IsLocked() ? 90 : 255) };
			Renderer::GetInstance().RenderTexture(*m_Style.pMarks, { panel.x + 6, panel.y + 4 }, source, { .Tint = { 255, 255, 255, alpha } });
		}
		font.Render(choice.Text, { panel.x + markSize + 12, panel.y + 6 }, style.Text);
	}
}
