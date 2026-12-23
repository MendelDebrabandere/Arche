#include "Arche/Physics/CollisionGrid.h"

#include <algorithm>
#include <glm/common.hpp>

#include "Arche/Physics/ColliderComponent.h"

using namespace arche;

namespace
{
	// A few times larger than most objects, so that they touch one to four cells
	constexpr float g_CellSize{ 64.f };

	std::uint64_t GetKey(int x, int y)
	{
		return static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32 | static_cast<std::uint32_t>(y);
	}

	template <typename Area, typename Function>
	void ForEachCell(const Area& area, const Function& function)
	{
		for (int y{ area.First.y }; y <= area.Last.y; ++y)
		{
			for (int x{ area.First.x }; x <= area.Last.x; ++x)
				function(GetKey(x, y));
		}
	}
}

void CollisionGrid::Add(ColliderComponent* pCollider)
{
	const Entry entry{ { m_NextNumber++, pCollider }, GetArea(pCollider->GetBox()) };
	m_Entries[pCollider] = entry;
	Insert(entry);
}

void CollisionGrid::Remove(const ColliderComponent* pCollider)
{
	const auto it{ m_Entries.find(pCollider) };
	if (it == m_Entries.end()) return;

	Erase(it->second);
	m_Entries.erase(it);
}

void CollisionGrid::Refresh(const ColliderComponent* pCollider)
{
	Refresh(m_Entries.at(pCollider));
}

void CollisionGrid::RefreshAll()
{
	for (auto& [pCollider, entry] : m_Entries)
		Refresh(entry);
}

void CollisionGrid::Refresh(Entry& entry)
{
	const Area area{ GetArea(entry.Self.second->GetBox()) };
	if (area == entry.Cells) return;

	Erase(entry);
	entry.Cells = area;
	Insert(entry);
}

std::vector<ColliderComponent*> CollisionGrid::FindNearby(const ColliderComponent* pCollider) const
{
	std::vector<ColliderComponent*> pOthers{ FindInCells(m_Entries.at(pCollider).Cells) };
	std::erase(pOthers, pCollider);
	return pOthers;
}

std::vector<ColliderComponent*> CollisionGrid::FindIn(const FloatRect& area) const
{
	std::vector<ColliderComponent*> pFound{ FindInCells(GetArea(area)) };
	std::erase_if(pFound, [&area](const ColliderComponent* pCollider) { return !pCollider->GetBox().Overlaps(area); });
	return pFound;
}

std::vector<ColliderComponent*> CollisionGrid::FindInCells(const Area& area) const
{
	std::vector<Item> found{ m_Huge };
	if (IsHuge(area))
	{
		found.clear();
		for (const auto& [pOther, entry] : m_Entries)
			found.push_back(entry.Self);
	}
	else
	{
		ForEachCell(area, [&](std::uint64_t key)
			{
				const auto it{ m_Cells.find(key) };
				if (it != m_Cells.end())
					found.insert(found.end(), it->second.begin(), it->second.end());
			});
	}

	// Larger ones share several cells. The order has to be the same every time, or else collisions would be too.
	std::ranges::sort(found);
	const auto doubles{ std::ranges::unique(found) };
	found.erase(doubles.begin(), doubles.end());

	std::vector<ColliderComponent*> pFound{};
	for (const auto& [number, pCollider] : found)
		pFound.push_back(pCollider);
	return pFound;
}

CollisionGrid::Area CollisionGrid::GetArea(const FloatRect& box)
{
	const glm::vec2 topLeft{ box.x, box.y };
	const glm::vec2 size{ box.w, box.h };
	return { glm::floor(topLeft / g_CellSize), glm::floor((topLeft + size) / g_CellSize) };
}

bool CollisionGrid::IsHuge(const Area& area)
{
	constexpr float maxCells{ 256.f };
	const glm::vec2 cells{ glm::vec2{ area.Last } - glm::vec2{ area.First } + 1.f };
	return cells.x * cells.y > maxCells;
}

void CollisionGrid::Insert(const Entry& entry)
{
	if (IsHuge(entry.Cells))
		m_Huge.push_back(entry.Self);
	else
		ForEachCell(entry.Cells, [&](std::uint64_t key) { m_Cells[key].push_back(entry.Self); });
}

void CollisionGrid::Erase(const Entry& entry)
{
	if (IsHuge(entry.Cells))
	{
		std::erase(m_Huge, entry.Self);
		return;
	}

	ForEachCell(entry.Cells, [&](std::uint64_t key)
		{
			std::vector<Item>& items{ m_Cells[key] };
			std::erase(items, entry.Self);
			if (items.empty())
				m_Cells.erase(key);
		});
}
