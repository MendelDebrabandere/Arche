#include "Tyche/Text/StyledText.h"

#include <stdexcept>

using namespace tyche;

namespace
{
	const std::string g_Pause{ "pause" };

	const TextStyle& FindStyle(const std::string& name, const TextStyles& styles)
	{
		const auto it{ styles.find(name) };
		if (it == styles.end())
			throw std::runtime_error("There is no text style called \"" + name + "\"");

		return it->second;
	}
}

std::vector<StyledLetter> tyche::ParseStyledText(const std::string& text, const TextStyles& styles)
{
	std::vector<StyledLetter> letters{};
	bool hasPause{};
	const auto addLetters = [&letters, &hasPause](const std::string& part, const TextStyle& style)
		{
			if (part.find('}') != std::string::npos)
				throw std::runtime_error("There is a } without a { in front of it");

			for (const char character : part)
			{
				// Spaces can get lost when the text is split into lines, so they don't hold on to a pause
				letters.push_back({ character, style, hasPause && character != ' ' });
				hasPause = hasPause && character == ' ';
			}
		};

	size_t position{};
	while (position < text.size())
	{
		const size_t open{ text.find('{', position) };
		addLetters(text.substr(position, open - position), {});
		if (open == std::string::npos) break;

		const size_t close{ text.find_first_of("{}", open + 1) };
		if (close == std::string::npos || text[close] == '{')
			throw std::runtime_error("A { needs its own }, and a tag can't be inside another tag");

		const std::string tag{ text.substr(open + 1, close - open - 1) };
		position = close + 1;

		if (tag == g_Pause)
		{
			hasPause = true;
			continue;
		}

		const size_t space{ tag.find(' ') };
		const TextStyle& style{ FindStyle(tag.substr(0, space), styles) };
		if (space == std::string::npos)
			throw std::runtime_error("{" + tag + "} has no text in it");
		addLetters(tag.substr(space + 1), style);
	}
	return letters;
}
