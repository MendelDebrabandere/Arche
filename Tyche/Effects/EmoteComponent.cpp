#include "Tyche/Effects/EmoteComponent.h"

#include <cmath>
#include <glm/common.hpp>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Rendering/Texture2D.h"
#include "Tyche/Scene/GameObject.h"

using namespace tyche;

namespace
{
	constexpr float g_PopTime{ 0.2f };
}

void EmoteComponent::SetTexture(const std::string& file, int count)
{
	m_pTexture = ResourceManager::GetInstance().LoadTexture(file);
	m_Count = count;
}

void EmoteComponent::Show(int index, float seconds)
{
	m_Index = index;
	m_TimeLeft = seconds;
	m_Scale.Start(0.f, 1.f, g_PopTime, Ease::Pop);
}

void EmoteComponent::Update()
{
	if (!IsShown()) return;

	const float timeBefore{ m_TimeLeft };
	m_TimeLeft -= Time::GetInstance().GetDelta();
	if (timeBefore > g_PopTime && m_TimeLeft <= g_PopTime)
		m_Scale.GoTo(0.f, g_PopTime, Ease::In);
	m_Scale.Update(Time::GetInstance().GetDelta());
}

void EmoteComponent::Render() const
{
	if (!IsShown()) return;

	const glm::ivec2 sheetSize{ m_pTexture->GetSize() };
	const Rect source{ sheetSize.x / m_Count * m_Index, 0, sheetSize.x / m_Count, sheetSize.y };
	const Rect area{ GetArea() };
	Renderer::GetInstance().RenderTexture(*m_pTexture, { area.x, area.y }, source, { .Scale = m_Scale.Get() });
}

void EmoteComponent::RenderOwnLight() const
{
	// Everything in the picture is as bright as it was drawn
	if (IsShown())
		Renderer::GetInstance().RenderRect(GetArea(), { 255, 255, 255, 255 });
}

Rect EmoteComponent::GetArea() const
{
	const glm::vec2 size{ m_pTexture->GetSize() * glm::vec2{ 1.f / static_cast<float>(m_Count), 1.f } * m_Scale.Get() };
	const glm::vec2 bottom{ m_pOwner->GetTransform()->GetWorldPosition() - glm::vec2{ 0.f, m_Height } };
	const glm::ivec2 topLeft{ glm::round(bottom - glm::vec2{ size.x / 2.f, size.y }) };
	return { topLeft.x, topLeft.y, static_cast<int>(std::ceil(size.x)), static_cast<int>(std::ceil(size.y)) };
}
