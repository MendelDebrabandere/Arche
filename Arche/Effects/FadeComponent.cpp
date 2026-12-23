#include "Arche/Effects/FadeComponent.h"

#include <algorithm>
#include <cmath>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/Timer.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/WipePattern.h"

using namespace arche;

FadeComponent::FadeComponent() = default;
FadeComponent::~FadeComponent() = default;

void FadeComponent::FadeTo(float darkness, float seconds)
{
	m_Target = darkness;

	if (seconds > 0.f)
		m_Speed = std::abs(m_Target - m_Darkness) / seconds;
	else
		m_Darkness = m_Target;
}

void FadeComponent::SetPattern(const std::string& file)
{
	if (file == m_PatternFile) return;

	m_PatternFile = file;
	m_pPattern = file.empty() ? nullptr : std::make_unique<WipePattern>(ResourceManager::GetInstance().GetFullPath(file));
}

void FadeComponent::Update()
{
	const float step{ m_Speed * Time::GetInstance().GetDelta() };
	m_Darkness += std::clamp(m_Target - m_Darkness, -step, step);
}

void FadeComponent::Render() const
{
	if (m_Darkness == 0.f) return;

	if (m_pPattern)
	{
		m_pPattern->Render(m_Darkness);
		return;
	}

	const auto& renderer{ Renderer::GetInstance() };
	const glm::ivec2& screen{ renderer.GetResolution() };
	renderer.RenderRect({ 0, 0, screen.x, screen.y }, { 0, 0, 0, static_cast<std::uint8_t>(m_Darkness * 255.f) });
}
