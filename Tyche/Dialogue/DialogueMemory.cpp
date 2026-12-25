#include "Tyche/Dialogue/DialogueMemory.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace tyche;

DialogueCondition DialogueMemory::ParseCondition(const std::string& text)
{
	const auto fail = [&text] { throw std::runtime_error("This is not a condition: " + text); };

	DialogueCondition condition{};
	std::istringstream words{ text };
	std::string word{};
	while (words >> word)
	{
		DialogueTest test{ word };
		const bool isNegated{ word == "not" };
		if (isNegated)
		{
			if (!(words >> test.Fact)) fail();
			test.Min = std::numeric_limits<int>::min();
			test.Max = 0;
		}

		if (words >> word && word != "and")
		{
			int number{};
			if (isNegated || !(words >> number)) fail();

			const bool isLess{ word == "<" || word == "<=" };
			const bool isMore{ word == ">" || word == ">=" };
			if (!isLess && !isMore && word != "=") fail();

			if (word == "<") --number;
			if (word == ">") ++number;
			test.Min = isLess ? std::numeric_limits<int>::min() : number;
			test.Max = isMore ? std::numeric_limits<int>::max() : number;

			if (words >> word && word != "and") fail();
		}
		if (word == "and" && (words >> std::ws).eof()) fail();
		condition.push_back(test);
	}
	return condition;
}

bool DialogueMemory::Holds(const DialogueCondition& condition) const
{
	return std::ranges::all_of(condition, [this](const DialogueTest& test)
		{
			const int value{ Get(test.Fact) };
			return value >= test.Min && value <= test.Max;
		});
}

int DialogueMemory::Get(const std::string& fact) const
{
	const auto it{ m_Facts.find(fact) };
	return it == m_Facts.end() ? 0 : it->second;
}

void DialogueMemory::Save(const std::filesystem::path& fullPath) const
{
	std::ofstream file{ fullPath };
	for (const auto& [fact, value] : m_Facts)
	{
		file << std::quoted(fact) << ' ' << value << '\n';
	}
	if (!file)
		throw std::runtime_error("Failed to save: " + fullPath.string());
}

bool DialogueMemory::Load(const std::filesystem::path& fullPath)
{
	std::ifstream file{ fullPath };
	if (!file) return false;

	Clear();
	std::string fact{};
	int value{};
	while (file >> std::quoted(fact) >> value)
	{
		Set(fact, value);
	}
	return true;
}
