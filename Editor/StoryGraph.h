#pragma once
#include <string>
#include <vector>
#include <glm/vec2.hpp>

namespace tyche
{
	class StoryEditor;

	/**
	 * Every section of a file as a block, with a place for each of them: the story goes from the left to the right, and
	 * sections that have nothing to do with each other are below each other. It decides all of that by itself.
	 */
	class StoryGraph final
	{
	public:
		// A way out of a block, with a row of its own
		struct Exit
		{
			std::string Label{};
			std::string Section{};
			int Target{ -1 }; // The block it leads to, or -1 for a section in another file
		};

		struct Block
		{
			std::string Section{};
			std::string Speaker{}; // Of the first line
			std::string Text{};
			std::vector<Exit> Exits{};
			glm::vec2 Position{};
			float Height{};
		};

		// All of these are in the size of the text
		static constexpr float Width{ 17.f };
		static constexpr float RowHeight{ 1.5f };
		static constexpr float HeaderHeight{ 1.8f };
		static constexpr float TextHeight{ 3.4f };

		StoryGraph() = default;
		StoryGraph(const StoryEditor& story, const std::string& file);

		const std::vector<Block>& GetBlocks() const { return m_Blocks; }
		// The middle of the row of an exit, from the top of its block
		static float GetExitHeight(size_t exit) { return HeaderHeight + TextHeight + RowHeight * (static_cast<float>(exit) + 0.5f); }

	private:
		void CreateBlocks(const StoryEditor& story, const std::string& file);
		// How many steps it is from the start of the story, without going around in circles
		std::vector<int> FindColumns() const;
		// Which blocks belong together, as a number for each block
		std::vector<int> FindGroups() const;
		void PlaceBlocks();
		// These return how far down they go
		float PlaceRows(const std::vector<int>& blocks, float top);
		float PlaceGroup(const std::vector<int>& blocks, const std::vector<int>& columns, float top);

		std::vector<Block> m_Blocks{};
	};
}
