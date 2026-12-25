#pragma once
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "Tyche/Rendering/Color.h"

namespace tyche
{
	enum class TextMotion
	{
		None,
		Shake,
		Wave,
		Bounce, // Each letter hops once when it shows up
		Flicker // Now and then a letter is another one for a moment
	};

	struct TextStyle
	{
		std::optional<tyche::Color> Color{}; // Without it, the text keeps its own color
		TextMotion Motion{ TextMotion::None };
		float Speed{ 1.f }; // How fast it is typed, compared to the text around it
	};

	using TextStyles = std::unordered_map<std::string, TextStyle>;

	struct StyledLetter
	{
		char Character{};
		TextStyle Style{};
		bool HasPause{}; // There is a silence before this letter
	};

	/**
	 * Reads text with tags in it, such as: I said {shake no}. {pause} Twice.
	 * The first word in a tag is the name of a style, and the rest of it is the text that gets this style.
	 * Throws an error when a tag is wrong.
	 */
	std::vector<StyledLetter> ParseStyledText(const std::string& text, const TextStyles& styles);
}
