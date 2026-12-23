#pragma once
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>
#include <glm/vec2.hpp>

#include "Arche/Core/Rect.h"

namespace arche
{
	class ColliderComponent;

	/**
	 * Finds the colliders that are close to each other, so that nobody has to look at the whole scene.
	 * The world is divided into square cells, and each cell knows which colliders touch it.
	 */
	class CollisionGrid final
	{
	public:
		void Add(ColliderComponent* pCollider);
		void Remove(const ColliderComponent* pCollider);
		bool Contains(const ColliderComponent* pCollider) const { return m_Entries.contains(pCollider); }

		// Call this after a collider moves or changes its size. Every fixed update begins with doing it for all of them.
		void Refresh(const ColliderComponent* pCollider);
		void RefreshAll();

		// The others in the same cells, in the order in which they were added. They don't have to overlap.
		std::vector<ColliderComponent*> FindNearby(const ColliderComponent* pCollider) const;
		// Everything that touches this area
		std::vector<ColliderComponent*> FindIn(const FloatRect& area) const;

	private:
		struct Area
		{
			glm::ivec2 First{};
			glm::ivec2 Last{};

			bool operator==(const Area& other) const = default;
		};

		// The number is the order in which it was added
		using Item = std::pair<std::uint64_t, ColliderComponent*>;

		struct Entry
		{
			Item Self{};
			Area Cells{};
		};

		static Area GetArea(const FloatRect& box);
		static bool IsHuge(const Area& area);

		std::vector<ColliderComponent*> FindInCells(const Area& area) const;
		void Insert(const Entry& entry);
		void Erase(const Entry& entry);
		void Refresh(Entry& entry);

		std::unordered_map<const ColliderComponent*, Entry> m_Entries{};
		std::unordered_map<std::uint64_t, std::vector<Item>> m_Cells{};
		std::vector<Item> m_Huge{}; // These would fill too many cells, so they are close to everything
		std::uint64_t m_NextNumber{};
	};
}
