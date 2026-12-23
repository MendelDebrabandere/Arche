#include "Arche/Effects/FadeComponent.h"

#include <algorithm>
#include <cmath>

#include "Arche/Core/Timer.h"
#include "Arche/Rendering/Renderer.h"

using namespace arche;

void FadeComponent::FadeTo(float darkness, float seconds)
{
	m_Target = darkness;

	if (seconds > 0.f)
		m_Speed = std::abs(m_Target - m_Darkness) / seconds;
	else
		m_Darkness = m_Target;
}

void FadeComponent::Update()
{
	const float step{ m_Speed * Time::GetInstance().GetDelta() };
	m_Darkness += std::clamp(m_Target - m_Darkness, -step, step);
}

void FadeComponent::Render() const
{
	const auto& renderer{ Renderer::GetInstance() };
	const glm::ivec2& screen{ renderer.GetResolution() };
	renderer.RenderRect({ 0, 0, screen.x, screen.y }, { 0, 0, 0, static_cast<std::uint8_t>(m_Darkness * 255.f) });
}
