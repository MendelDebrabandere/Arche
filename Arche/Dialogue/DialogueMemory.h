#pragma once
#include <filesystem>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace arche
{
	// Something that has to be remembered as a number in this range
	struct DialogueTest
	{
		std::string Fact{};
		int Min{ 1 };
		int Max{ std::numeric_limits<int>::max() };
	};

	/**
	 * Tests that all have to hold, written like this:
	 *
	 * met_guard                       it happened at least once
	 * not met_guard                   it never happened
	 * trust >= 3 and not met_guard    also with =, <, > and <=
	 */
	using DialogueCondition = std::vector<DialogueTest>;

	/**
	 * What has happened in the story so far. Each fact is a number, and 0 means that it never happened.
	 */
	class DialogueMemory final
	{
	public:
		// Throws an error when it isn't written well. An empty text always holds.
		static DialogueCondition ParseCondition(const std::string& text);

		bool Holds(const DialogueCondition& condition) const;

		int Get(const std::string& fact) const;
		bool Has(const std::string& fact) const { return Get(fact) > 0; }
		// Also true for a fact that was set to 0
		bool Knows(const std::string& fact) const { return m_Facts.contains(fact); }
		void Set(const std::string& fact, int value = 1) { m_Facts[fact] = value; }
		void Clear() { m_Facts.clear(); }

		void Save(const std::filesystem::path& fullPath) const;
		// Returns false when there is nothing to load
		bool Load(const std::filesystem::path& fullPath);

	private:
		std::unordered_map<std::string, int> m_Facts{};
	};
}
