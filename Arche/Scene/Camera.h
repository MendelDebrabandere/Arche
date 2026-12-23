#pragma once
#include <glm/vec2.hpp>

namespace arche
{
	/**
	 * Which part of the world a scene shows. The interface doesn't move, zoom or shake along with it.
	 */
	class Camera final
	{
	public:
		// How the picture of the world ends up on the screen: this position on it is in the middle
		struct View
		{
			glm::vec2 Center{};
			float Zoom{ 1.f };
		};

		// The top left corner of what the screen shows without any zoom. This is a cut: the camera is there right away.
		void SetPosition(const glm::vec2& position);
		const glm::vec2& GetPosition() const { return m_Position; }

		// Call this every update to stay with something that moves. The speed is how fast it catches up, such as 5
		// for a camera that is a little behind. With 0 it always is where it should be.
		void Follow(const glm::vec2& position, float speed);

		// Moves closer to this position in the world. A zoom of 1 is normal, and it can't show more than that.
		void ZoomTo(float zoom, const glm::vec2& focus, float seconds);
		void ZoomOut(float seconds) { ZoomTo(1.f, m_Focus, seconds); }
		bool IsZooming() const { return m_ZoomTime < m_ZoomDuration; }

		// Starts with this many pixels to every side, and calms down until it stops
		void Shake(float pixels, float seconds);

		void Update();

		View GetView(const glm::vec2& screenSize) const;

	private:
		glm::vec2 m_Position{};
		glm::vec2 m_Target{};
		glm::vec2 m_Lag{}; // How far the camera is behind

		float m_Zoom{ 1.f };
		float m_StartZoom{ 1.f };
		float m_EndZoom{ 1.f };
		glm::vec2 m_Focus{};
		glm::vec2 m_StartFocus{};
		glm::vec2 m_EndFocus{};
		float m_ZoomTime{};
		float m_ZoomDuration{};

		float m_ShakePixels{};
		float m_ShakeDuration{};
		float m_ShakeTimeLeft{};
	};
}
