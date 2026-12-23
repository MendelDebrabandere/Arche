#include "Arche/Rendering/SpriteComponent.h"

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/Timer.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/GameObject.h"

using namespace arche;

void SpriteComponent::Update()
{
	if (m_IsPaused && !IsPlayingOnce()) return;

	const SpriteAnimation& animation{ GetAnimation() };
	m_FrameTime += Time::GetInstance().GetDelta();
	if (m_FrameTime < animation.FrameTime) return;

	const int frameCount{ animation.FrameCount == 0 ? animation.Rows * animation.Columns : animation.FrameCount };
	if (m_FrameIndex + 1 < animation.FirstFrame + frameCount)
	{
		ShowFrame(m_FrameIndex + 1);
		return;
	}

	if (IsPlayingOnce())
	{
		m_OneTimeAnimation.reset();
		Restart();
	}
	else
		ShowFrame(animation.FirstFrame);
}

void SpriteComponent::Render() const
{
	Render(1.f, false);
}

void SpriteComponent::RenderLight() const
{
	if (m_OwnLight > 0.f)
		Render(m_OwnLight, true);
}

void SpriteComponent::Render(float strength, bool isLight) const
{
	if (!m_IsVisible) return;

	const glm::vec2 position{ m_pOwner->GetTransform()->GetWorldPosition() + m_RenderOffset };
	Renderer::GetInstance().RenderTexture(*m_pTexture, position, m_Frame,
		{ .Tint = { 255, 255, 255, static_cast<std::uint8_t>(strength * 255.f) }, .Scale = m_Scale, .IsFlipped = m_IsFlipped, .IsLight = isLight });
}

void SpriteComponent::SetTexture(const std::string& filename)
{
	m_pTexture = ResourceManager::GetInstance().LoadTexture(filename);
	Play({});
}

void SpriteComponent::Play(const SpriteAnimation& animation)
{
	m_Animation = animation;
	m_OneTimeAnimation.reset();
	Restart();
}

void SpriteComponent::PlayOnce(const SpriteAnimation& animation)
{
	m_OneTimeAnimation = animation;
	Restart();
}

void SpriteComponent::Restart()
{
	ShowFrame(GetAnimation().FirstFrame + GetAnimation().StartFrame);
}

void SpriteComponent::ShowFrame(int index)
{
	m_FrameIndex = index;
	m_FrameTime = 0.f;

	const SpriteAnimation& animation{ GetAnimation() };
	const glm::ivec2 textureSize{ m_pTexture->GetSize() };
	const int width{ textureSize.x / animation.Columns };
	const int height{ textureSize.y / animation.Rows };
	m_Frame = { index % animation.Columns * width, index / animation.Columns * height, width, height };
}
