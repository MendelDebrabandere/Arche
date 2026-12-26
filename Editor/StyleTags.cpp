#include "Editor/StyleTags.h"

#include <algorithm>
#include <optional>

using namespace tyche;

namespace
{
	const std::string g_Pause{ "{pause}" };

	// From its { up to and with its }, when this position is somewhere in between
	std::optional<TextRange> FindTag(const std::string& text, size_t position)
	{
		if (position == 0) return std::nullopt;

		const size_t open{ text.find_last_of("{}", position - 1) };
		if (open == std::string::npos || text[open] == '}') return std::nullopt;

		const size_t close{ text.find('}', open) };
		if (close == std::string::npos) return std::nullopt;
		return TextRange{ open, close + 1 };
	}

	std::string GetStyle(const std::string& tag)
	{
		return tag.substr(1, tag.find_first_of(" }") - 1);
	}

	// Without the tags, except for the pauses
	std::string RemoveStyles(const std::string& text)
	{
		std::string result{};
		size_t position{};
		while (position < text.size())
		{
			const size_t open{ text.find('{', position) };
			result += text.substr(position, open - position);
			const size_t close{ text.find('}', std::min(open, text.size())) };
			if (close == std::string::npos) break;

			const std::string tag{ text.substr(open, close + 1 - open) };
			const size_t space{ tag.find(' ') };
			if (tag == g_Pause)
				result += tag;
			else if (space != std::string::npos)
				result += tag.substr(space + 1, tag.size() - space - 2);
			position = close + 1;
		}
		return result;
	}

	// A tag can't be inside another one, so the words between two pauses each get their own
	std::string AddStyle(const std::string& text, const std::string& style)
	{
		std::string result{};
		size_t position{};
		while (position < text.size())
		{
			const size_t pause{ text.find(g_Pause, position) };
			const std::string part{ text.substr(position, pause - position) };
			const size_t first{ part.find_first_not_of(' ') };
			if (first == std::string::npos)
				result += part;
			else
			{
				const size_t last{ part.find_last_not_of(' ') + 1 };
				result += part.substr(0, first) + "{" + style + " " + part.substr(first, last - first) + "}" + part.substr(last);
			}
			if (pause == std::string::npos) break;

			result += g_Pause;
			position = pause + g_Pause.size();
		}
		return result;
	}

	void SelectWord(const std::string& text, TextRange& range)
	{
		while (range.Start > 0 && text[range.Start - 1] != ' ' && text[range.Start - 1] != '}')
			--range.Start;
		while (range.End < text.size() && text[range.End] != ' ' && text[range.End] != '{')
			++range.End;
	}

	void KeepInside(const std::string& text, TextRange& range)
	{
		range.End = std::min(range.End, text.size());
		range.Start = std::min(range.Start, range.End);
	}
}

void tyche::ToggleStyle(std::string& text, TextRange& range, const std::string& style)
{
	KeepInside(text, range);
	const auto startTag{ FindTag(text, range.Start) };
	const auto endTag{ FindTag(text, range.End) };
	if (range.Start == range.End && !startTag)
		SelectWord(text, range);

	// Half a tag isn't possible
	if (startTag)
		range = { startTag->Start, std::max(range.End, startTag->End) };
	if (endTag)
		range.End = std::max(range.End, endTag->End);

	const std::string before{ text.substr(range.Start, range.End - range.Start) };
	const std::string words{ RemoveStyles(before) };
	const bool hasStyle{ before.starts_with('{') && before.find('}') == before.size() - 1 && GetStyle(before) == style };
	const std::string after{ hasStyle ? words : AddStyle(words, style) };
	text.replace(range.Start, before.size(), after);
	range.End = range.Start + after.size();
}

void tyche::InsertPause(std::string& text, TextRange& range)
{
	KeepInside(text, range);
	size_t position{ range.Start };
	if (const auto tag{ FindTag(text, position) })
		position = tag->End;

	// With a space on both sides, like the ones that people write
	std::string pause{ g_Pause };
	if (position > 0 && text[position - 1] != ' ')
		pause = " " + pause;
	if (position < text.size() && text[position] != ' ')
		pause += " ";
	text.insert(position, pause);
	range = { position + pause.size(), position + pause.size() };
}
