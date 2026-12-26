#include "Editor/StoryGraph.h"

#include <algorithm>
#include <functional>
#include <map>
#include <numeric>
#include <variant>

#include "Editor/StoryEditor.h"

using namespace tyche;

namespace
{
	constexpr float g_ColumnGap{ 5.f };
	constexpr float g_BlockGap{ 1.5f };

	// What someone reads next to an arrow
	std::string GetLabel(const DialogueText::Line& line)
	{
		if (const auto pChoice{ std::get_if<DialogueChoice>(&line.Meaning) }) return pChoice->Text;
		if (const auto pCommand{ std::get_if<DialogueCommand>(&line.Meaning) }) return pCommand->Name + " " + pCommand->Arguments.front();

		const size_t condition{ line.Text.rfind(" if ") };
		return condition == std::string::npos ? "" : line.Text.substr(condition + 1);
	}
}

StoryGraph::StoryGraph(const StoryEditor& story, const std::string& file)
{
	CreateBlocks(story, file);
	PlaceBlocks();
}

void StoryGraph::CreateBlocks(const StoryEditor& story, const std::string& file)
{
	const DialogueText& text{ story.GetText(file) };
	std::map<std::string, int> indices{};
	for (const DialogueText::Section& section : text.GetSections())
		indices.emplace(section.Name, static_cast<int>(indices.size()));

	for (const DialogueText::Section& section : text.GetSections())
	{
		Block block{ section.Name };
		for (size_t i{ section.Start }; i < section.End && block.Speaker.empty(); ++i)
		{
			if (const auto pLine{ std::get_if<DialogueLine>(&text.GetLines()[i].Meaning) })
			{
				block.Speaker = pLine->Speaker;
				block.Text = pLine->Text;
			}
		}
		for (const StoryEditor::Link& link : story.GetLinks(file, section))
		{
			const auto it{ indices.find(link.Section) };
			block.Exits.push_back({ GetLabel(text.GetLines()[link.Line]), link.Section, it == indices.end() ? -1 : it->second });
		}
		block.Height = HeaderHeight + TextHeight + RowHeight * static_cast<float>(block.Exits.size());
		m_Blocks.push_back(block);
	}
}

std::vector<int> StoryGraph::FindColumns() const
{
	// First an order in which every block comes before the ones it leads to. An arrow back to a block that is still being
	// visited goes around in a circle, so that one doesn't count.
	enum class State { New, Visiting, Done };
	std::vector<State> states(m_Blocks.size(), State::New);
	std::vector<std::vector<int>> targets(m_Blocks.size());
	std::vector<int> order{};
	const std::function<void(int)> visit = [&](int block)
		{
			states[block] = State::Visiting;
			for (const Exit& exit : m_Blocks[block].Exits)
			{
				if (exit.Target < 0 || states[exit.Target] == State::Visiting) continue;

				targets[block].push_back(exit.Target);
				if (states[exit.Target] == State::New)
					visit(exit.Target);
			}
			states[block] = State::Done;
			order.push_back(block);
		};
	for (int i{}; i < static_cast<int>(m_Blocks.size()); ++i)
	{
		if (states[i] == State::New)
			visit(i);
	}

	std::vector<int> columns(m_Blocks.size());
	std::for_each(order.rbegin(), order.rend(), [&](int block)
		{
			for (const int target : targets[block])
				columns[target] = std::max(columns[target], columns[block] + 1);
		});
	return columns;
}

std::vector<int> StoryGraph::FindGroups() const
{
	std::vector<int> groups(m_Blocks.size());
	std::iota(groups.begin(), groups.end(), 0);
	for (size_t i{}; i < m_Blocks.size(); ++i)
	{
		for (const Exit& exit : m_Blocks[i].Exits)
		{
			if (exit.Target >= 0)
				std::ranges::replace(groups, std::max(groups[i], groups[exit.Target]), std::min(groups[i], groups[exit.Target]));
		}
	}
	return groups;
}

void StoryGraph::PlaceBlocks()
{
	const std::vector<int> columns{ FindColumns() };
	const std::vector<int> groups{ FindGroups() };
	std::map<int, std::vector<int>> blocks{}; // In the order of the file
	for (int i{}; i < static_cast<int>(m_Blocks.size()); ++i)
		blocks[groups[i]].push_back(i);

	// Everything stays in the order of the file. The ones that lead nowhere fill a row together.
	float top{};
	std::vector<int> alone{};
	for (const auto& [first, group] : blocks)
	{
		if (group.size() == 1)
		{
			alone.push_back(first);
			continue;
		}
		top = PlaceRows(alone, top);
		alone.clear();
		top = PlaceGroup(group, columns, top) + g_BlockGap * 2.f;
	}
	PlaceRows(alone, top);
}

float StoryGraph::PlaceRows(const std::vector<int>& blocks, float top)
{
	constexpr size_t perRow{ 5 };
	for (size_t i{}; i < blocks.size(); i += perRow)
	{
		float height{};
		for (size_t j{ i }; j < std::min(i + perRow, blocks.size()); ++j)
		{
			Block& block{ m_Blocks[static_cast<size_t>(blocks[j])] };
			block.Position = { static_cast<float>(j - i) * (Width + g_BlockGap), top };
			height = std::max(height, block.Height);
		}
		top += height + g_BlockGap * 2.f;
	}
	return top;
}

float StoryGraph::PlaceGroup(const std::vector<int>& blocks, const std::vector<int>& columns, float top)
{
	// Where the arrows to a block come from, so that they can be as straight as possible
	std::vector<std::vector<float>> arrows(m_Blocks.size());
	std::map<int, std::vector<int>> inColumns{};
	for (const int block : blocks)
		inColumns[columns[block]].push_back(block);

	float bottom{ top };
	for (auto& [column, members] : inColumns)
	{
		const auto getGoal = [&arrows, top](int block)
			{
				const std::vector<float>& heights{ arrows[block] };
				return heights.empty() ? top : std::accumulate(heights.begin(), heights.end(), 0.f) / static_cast<float>(heights.size()) - HeaderHeight / 2.f;
			};
		std::ranges::stable_sort(members, {}, getGoal);

		float next{ top };
		for (const int index : members)
		{
			Block& block{ m_Blocks[index] };
			block.Position = { static_cast<float>(column) * (Width + g_ColumnGap), std::max(next, getGoal(index)) };
			next = block.Position.y + block.Height + g_BlockGap;
			bottom = std::max(bottom, next);
			for (size_t i{}; i < block.Exits.size(); ++i)
			{
				if (block.Exits[i].Target >= 0)
					arrows[block.Exits[i].Target].push_back(block.Position.y + GetExitHeight(i));
			}
		}
	}
	return bottom;
}
