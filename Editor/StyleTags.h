#pragma once
#include <string>

/**
 * Puts {tags} around words, see ParseStyledText for what they do.
 */
namespace tyche
{
	// A part of a text, counted in letters
	struct TextRange
	{
		size_t Start{};
		size_t End{}; // One after the last letter
	};

	// Gives these words the style, or takes it away when they have it already. Without any words, it is for the word around it.
	// Afterwards the range is around what was changed.
	void ToggleStyle(std::string& text, TextRange& range, const std::string& style);

	// A silence where the range starts, unless that is in the middle of a tag
	void InsertPause(std::string& text, TextRange& range);
}
