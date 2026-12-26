#pragma once
#include <string>
#include <glm/vec2.hpp>

#include "Tyche/Rendering/Color.h"
#include "Tyche/Text/StyledText.h"

struct ImVec4;

namespace tyche
{
	ImVec4 ToImGui(const Color& color);

	// Text of a conversation with its {tags} as colors, and a small sign for each pause. Returns how high it is.
	// Without drawing, it only measures.
	float DrawStyledText(const std::string& text, const TextStyles& styles, const glm::vec2& position, float width, bool isDrawing = true);
}
