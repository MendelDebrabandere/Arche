#include "Arche/Sound/Hearing.h"

#include <algorithm>
#include <cmath>

#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/Camera.h"

using namespace arche;

Hearing arche::Hear(const Camera& camera, const glm::vec2& position)
{
	const glm::vec2 screen{ Renderer::GetInstance().GetResolution() };
	const Camera::View view{ camera.GetView(screen) };

	// 1 is the edge of the screen
	const float offset{ (position.x - camera.GetPosition().x - view.Center.x) * view.Zoom / (screen.x / 2.f) };
	constexpr float panAtEdge{ 0.6f };
	constexpr float volumeAtEdge{ 0.7f };
	constexpr float silentOffset{ 2.f };

	const float distance{ std::abs(offset) };
	const float volume{ distance < 1.f ? std::lerp(1.f, volumeAtEdge, distance) : volumeAtEdge * (silentOffset - distance) / (silentOffset - 1.f) };
	return { std::clamp(offset * panAtEdge, -1.f, 1.f), std::max(volume, 0.f) };
}
