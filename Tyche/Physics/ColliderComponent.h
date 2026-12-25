#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>
#include <glm/vec2.hpp>

#include "Tyche/Core/Rect.h"
#include "Tyche/Scene/Component.h"

namespace tyche
{
	class CollisionGrid;

	/**
	 * A box that knows which other boxes it touches. Its position is the top left corner.
	 * The colliders of an object and its children belong together, so they don't touch each other.
	 */
	class ColliderComponent final : public Component
	{
	public:
		enum class Side
		{
			Left,
			Right,
			Top,
			Bottom
		};

		// The side that is the least deep inside the other one, which is the shortest way out
		struct Overlap
		{
			Side WayOut{};
			float Depth{};
		};

		~ColliderComponent() override;

		void Initialize() override;
		void FixedUpdate() override;
		void Render() const override;
		void DescribeProperties(PropertyList& properties) override;

		void SetSize(const glm::vec2& size);
		const glm::vec2& GetSize() const { return m_Size; }
		const glm::vec2& GetPosition() const;
		FloatRect GetBox() const;

		// Each bit is a layer, such as 1 for the world and 2 for coins. Two colliders only touch
		// when both of them collide with a layer of the other one. Everything touches everything until this is set.
		void SetLayers(std::uint32_t layers, std::uint32_t collidesWith);

		// Called every fixed update for everything that overlaps with this
		void SetOverlapFunction(std::function<void(GameObject*)> overlapFunction);

		// Edges that only just touch count too
		std::optional<Overlap> GetOverlap(const ColliderComponent* pOther) const;

		// Everything close enough to possibly touch this, without looking at the whole scene
		std::vector<ColliderComponent*> FindNearby();

		// False for a pointer from FindNearby when that collider has been deleted since then, or when it can't be touched anymore
		bool CanTouch(const ColliderComponent* pOther) const;

		// Lamps with shadows can't shine through this
		void SetBlockingLight(bool isBlocking) { m_IsBlockingLight = isBlocking; }
		bool IsBlockingLight() const { return m_IsBlockingLight; }

		// Shows the box, to find mistakes
		void SetRendering(bool isRendering) { m_IsRendering = isRendering; }

	private:
		CollisionGrid* m_pGrid{};

		glm::vec2 m_Size{};
		std::uint32_t m_Layers{ 1 };
		std::uint32_t m_CollidesWith{ ~0u };

		bool m_IsBlockingLight{};
		bool m_IsRendering{};
		std::function<void(GameObject*)> m_OverlapFunction{};
	};
}
