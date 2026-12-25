#include "Tyche/Scene/Camera.h"

#include <cmath>
#include <glm/common.hpp>

#include "Tyche/Core/Timer.h"

using namespace tyche;

void Camera::SetPosition(const glm::vec2& position)
{
	m_Position = position;
	m_Target = position;
	m_Lag = {};
}

void Camera::Follow(const glm::vec2& position, float speed)
{
	m_Lag += m_Target - position;
	m_Lag *= speed > 0.f ? std::exp(-speed * Time::GetInstance().GetDelta()) : 0.f;
	m_Target = position;

	// In whole pixels behind, because otherwise whoever it follows would shake on the screen
	m_Position = m_Target + glm::round(m_Lag);
}

void Camera::ZoomTo(float zoom, const glm::vec2& focus, float seconds)
{
	m_StartZoom = m_Zoom;
	m_EndZoom = glm::max(zoom, 1.f);
	m_StartFocus = m_Zoom > 1.f ? m_Focus : focus;
	m_EndFocus = focus;
	m_ZoomTime = 0.f;
	m_ZoomDuration = seconds;

	if (seconds > 0.f) return;
	m_Zoom = m_EndZoom;
	m_Focus = m_EndFocus;
}

void Camera::Shake(float pixels, float seconds)
{
	m_ShakePixels = pixels;
	m_ShakeDuration = seconds;
	m_ShakeTimeLeft = seconds;
}

void Camera::Update()
{
	const float deltaTime{ Time::GetInstance().GetDelta() };
	m_ShakeTimeLeft = glm::max(m_ShakeTimeLeft - deltaTime, 0.f);

	if (!IsZooming()) return;

	// Starts and stops gently
	m_ZoomTime += deltaTime;
	const float progress{ glm::smoothstep(0.f, m_ZoomDuration, m_ZoomTime) };
	m_Zoom = glm::mix(m_StartZoom, m_EndZoom, progress);
	m_Focus = glm::mix(m_StartFocus, m_EndFocus, progress);
}

Camera::View Camera::GetView(const glm::vec2& screenSize) const
{
	const float shake{ m_ShakeTimeLeft > 0.f ? m_ShakePixels * m_ShakeTimeLeft / m_ShakeDuration : 0.f };

	// It moves a tiny bit closer while it shakes, so that the edge of the picture is never on the screen
	const float shortSide{ glm::min(screenSize.x, screenSize.y) };
	const float zoom{ glm::max(m_Zoom, shortSide / glm::max(shortSide - shake * 2.f, 1.f)) };

	const glm::vec2 furthest{ screenSize / zoom / 2.f + shake };
	const glm::vec2 center{ glm::clamp(m_Focus - m_Position, furthest, glm::max(screenSize - furthest, furthest)) };

	// Two waves that don't line up look random
	const glm::vec2 offset{ std::sin(m_ShakeTimeLeft * 71.f), std::sin(m_ShakeTimeLeft * 53.f) };
	return { center + offset * shake, zoom };
}
