#include "Tyche/Rendering/SpriteComponent.h"

#include <stdexcept>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/PropertyList.h"

using namespace tyche;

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
	Render({ 255, 255, 255, 255 });
}

void SpriteComponent::RenderOwnLight() const
{
	const auto brightness{ static_cast<std::uint8_t>(m_OwnLight * 255.f) };
	Render({ brightness, brightness, brightness, 255 });
}

void SpriteComponent::Render(const Color& tint) const
{
	if (!m_IsVisible || !m_pTexture) return;

	const glm::vec2 position{ m_pOwner->GetTransform()->GetWorldPosition() + m_RenderOffset };
	Renderer::GetInstance().RenderTexture(*m_pTexture, position, m_Frame,
		{ .Tint = tint, .Scale = m_Scale, .IsFlipped = m_IsFlipped });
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
	if (!m_pTexture) return;

	const SpriteAnimation& animation{ GetAnimation() };
	const glm::ivec2 textureSize{ m_pTexture->GetSize() };
	const int width{ textureSize.x / animation.Columns };
	const int height{ textureSize.y / animation.Rows };
	m_Frame = { index % animation.Columns * width, index / animation.Columns * height, width, height };
}

std::optional<FloatRect> SpriteComponent::GetWorldArea() const
{
	if (!m_pTexture) return std::nullopt;

	const glm::vec2 position{ m_pOwner->GetTransform()->GetWorldPosition() + m_RenderOffset };
	const glm::vec2 size{ GetSize() };
	return FloatRect{ position.x, position.y, size.x, size.y };
}

void SpriteComponent::DescribeProperties(PropertyList& properties)
{
	const std::string file{ m_pTexture ? m_pTexture->GetFile() : "" };
	properties.Add("texture", file, [this](const std::string& newFile)
		{
			m_pTexture = ResourceManager::GetInstance().LoadTexture(newFile);
			Restart();
		});
	properties.Add("offset", m_RenderOffset);
	properties.Add("scale", m_Scale);
	properties.Add("flipped", m_IsFlipped);
	properties.Add("own_light", m_OwnLight);

	const auto addAnimation = [this, &properties](const std::string& name, auto& value)
		{
			properties.Add(name, value, [this, &value](const auto& newValue)
				{
					value = newValue;
					Restart();
				});
		};
	const auto addFrameCount = [this, &properties](const std::string& name, int& value)
		{
			properties.Add(name, value, [this, &value](int newValue)
				{
					if (newValue < 1)
						throw std::runtime_error("needs at least 1");
					value = newValue;
					Restart();
				});
		};
	addFrameCount("rows", m_Animation.Rows);
	addFrameCount("columns", m_Animation.Columns);
	addAnimation("first_frame", m_Animation.FirstFrame);
	addAnimation("frame_count", m_Animation.FrameCount);
	addAnimation("start_frame", m_Animation.StartFrame);
	addAnimation("frame_time", m_Animation.FrameTime);
}
