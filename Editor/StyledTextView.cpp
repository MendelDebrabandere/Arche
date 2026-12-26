#include "Editor/StyledTextView.h"

#include <exception>
#include <vector>
#include <imgui.h>

using namespace tyche;

namespace
{
	// Goes from left to right, and to the next line when a word doesn't fit
	class TextFlow final
	{
	public:
		TextFlow(const glm::vec2& position, float width, bool isDrawing)
			: m_Start{ position }, m_Width{ width }, m_IsDrawing{ isDrawing }
		{
		}

		void AddWord(const std::vector<StyledLetter>& letters, size_t start, size_t end)
		{
			const float width{ Measure(letters, start, end) };
			if (m_Pen.x > 0.f && m_Pen.x + width > m_Width)
				m_Pen = { 0.f, m_Pen.y + ImGui::GetTextLineHeightWithSpacing() };

			for (size_t i{ start }; i < end;)
			{
				if (letters[i].HasPause)
					AddPause();

				// The letters with the same color go together
				size_t next{ i + 1 };
				while (next < end && !letters[next].HasPause && IsSame(letters[next].Style, letters[i].Style))
					++next;
				AddPart(letters, i, next);
				i = next;
			}
		}

		float GetHeight() const { return m_Pen.y + ImGui::GetTextLineHeight(); }

	private:
		static bool IsStyled(const TextStyle& style) { return style.Color || style.Motion != TextMotion::None || style.Speed != 1.f; }

		static bool IsSame(const TextStyle& left, const TextStyle& right)
		{
			return left.Motion == right.Motion && left.Speed == right.Speed && ToU32(left) == ToU32(right);
		}

		static ImU32 ToU32(const TextStyle& style)
		{
			return style.Color ? ImGui::GetColorU32(ToImGui(*style.Color)) : ImGui::GetColorU32(ImGuiCol_Text);
		}

		static float GetPauseWidth() { return ImGui::GetFontSize() * 0.75f; }

		static float Measure(const std::vector<StyledLetter>& letters, size_t start, size_t end)
		{
			float width{};
			std::string word{};
			for (size_t i{ start }; i < end; ++i)
			{
				word += letters[i].Character;
				if (letters[i].HasPause)
					width += GetPauseWidth();
			}
			return width + ImGui::CalcTextSize(word.c_str()).x;
		}

		// Two small lines, like on the button of a music player
		void AddPause()
		{
			if (m_IsDrawing)
			{
				const float size{ ImGui::GetFontSize() };
				for (const float x : { 0.12f, 0.36f })
				{
					const ImVec2 corner{ m_Start.x + m_Pen.x + x * size, m_Start.y + m_Pen.y + 0.3f * size };
					ImGui::GetWindowDrawList()->AddRectFilled(corner, { corner.x + 0.12f * size, corner.y + 0.5f * size }, ImGui::GetColorU32(ImGuiCol_TextDisabled));
				}
			}
			m_Pen.x += GetPauseWidth();
		}

		void AddPart(const std::vector<StyledLetter>& letters, size_t start, size_t end)
		{
			std::string part{};
			for (size_t i{ start }; i < end; ++i)
				part += letters[i].Character;

			const float width{ ImGui::CalcTextSize(part.c_str()).x };
			if (m_IsDrawing)
			{
				const ImVec2 corner{ m_Start.x + m_Pen.x, m_Start.y + m_Pen.y };
				const TextStyle& style{ letters[start].Style };
				ImGui::GetWindowDrawList()->AddText(corner, ToU32(style), part.c_str());

				// Some styles have no color of their own
				const float bottom{ corner.y + ImGui::GetTextLineHeight() };
				if (IsStyled(style))
					ImGui::GetWindowDrawList()->AddLine({ corner.x, bottom }, { corner.x + width, bottom }, ImGui::GetColorU32(ToU32(style), 0.5f));
			}
			m_Pen.x += width;
		}

		glm::vec2 m_Start{};
		float m_Width{};
		bool m_IsDrawing{};
		glm::vec2 m_Pen{};
	};
}

ImVec4 tyche::ToImGui(const Color& color)
{
	constexpr float most{ 255.f };
	return { color.r / most, color.g / most, color.b / most, color.a / most };
}

float tyche::DrawStyledText(const std::string& text, const TextStyles& styles, const glm::vec2& position, float width, bool isDrawing)
{
	std::vector<StyledLetter> letters{};
	try
	{
		letters = ParseStyledText(text, styles);
	}
	catch (const std::exception&)
	{
		// With a mistake in the tags, it shows exactly what is there
		for (const char letter : text)
			letters.push_back({ letter });
	}

	// Each word has the space after it
	TextFlow flow{ position, width, isDrawing };
	size_t start{};
	for (size_t i{}; i < letters.size(); ++i)
	{
		if (letters[i].Character == ' ' || i + 1 == letters.size())
		{
			flow.AddWord(letters, start, i + 1);
			start = i + 1;
		}
	}
	return flow.GetHeight();
}
