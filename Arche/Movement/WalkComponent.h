#pragma once
#include <functional>
#include <optional>
#include <vector>
#include <glm/vec2.hpp>

#include "Arche/Core/Rect.h"

#include "Arche/Scene/Component.h"

namespace arche
{
	class SpriteComponent;

	// The rows of a walking sprite sheet
	enum class WalkDirection
	{
		Down,
		Right,
		Left,
		Up
	};

	/**
	 * Walks its owner around a world seen from above, and animates its sprite.
	 * The sprite sheet has a row for each direction, and its first column is standing still.
	 */
	class WalkComponent final : public Component
	{
	public:
		void Update() override;

		// Walks this way during the next update. Call it every frame to keep walking.
		void Walk(const glm::vec2& direction) { m_Input += direction; }

		// Walks to this position by itself
		void WalkTo(const glm::vec2& position) { m_Destination = position; }
		bool HasArrived() const { return !m_Destination.has_value(); }

		// Stands still, looking this way
		void Face(WalkDirection direction);
		WalkDirection GetDirection() const { return m_Direction; }

		// Walk doesn't leave this area, but WalkTo can. Without it, there is no limit.
		void SetBounds(const FloatRect& bounds) { m_Bounds = bounds; }
		bool IsInBounds(const glm::vec2& position) const;

		// Walk goes around these areas of the ground, but WalkTo can go through them
		void SetObstacles(const std::vector<FloatRect>& obstacles) { m_Obstacles = obstacles; }

		// How much ground the owner takes up, with its position in the middle
		void SetFootprint(const glm::vec2& size) { m_Footprint = size; }

		// 1 is a normal walk, and 2 is twice as fast
		void SetSpeed(float speed) { m_Speed = speed; }

		// How many frames one direction has, and how long each of them shows
		void SetAnimation(int frameCount, float frameTime);

		// Happens each time a foot comes down, which is twice in the animation of a direction
		void SetStepHandler(const std::function<void()>& handler) { m_StepHandler = handler; }

	private:
		void Move(const glm::vec2& direction);
		WalkDirection GetInputDirection() const;
		glm::vec2 SlideAlongObstacles(const glm::vec2& from, const glm::vec2& to) const;
		bool IsBlocked(const glm::vec2& from, const glm::vec2& to) const;
		void Animate(bool isWalking);
		void CountSteps(bool isWalking);

		glm::vec2 m_Input{};
		glm::vec2 m_LastInput{};
		std::optional<glm::vec2> m_Destination{};
		std::optional<FloatRect> m_Bounds{};
		std::vector<FloatRect> m_Obstacles{};
		glm::vec2 m_Footprint{ 12.f, 4.f };

		WalkDirection m_Direction{ WalkDirection::Down };
		float m_Speed{ 1.f };
		int m_FrameCount{ 4 };
		float m_FrameTime{ 0.13f };
		std::function<void()> m_StepHandler{};
		float m_StepTime{};

		// What the sprite is showing, to only restart the animation when it changes
		std::optional<WalkDirection> m_ShownDirection{};
		bool m_IsShownWalking{};
	};
}
