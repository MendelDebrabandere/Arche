#include "Tyche/Effects/ParticleComponent.h"

#include <cmath>
#include <glm/common.hpp>

#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/PropertyList.h"

using namespace tyche;

namespace
{
	std::uint8_t Mix(std::uint8_t start, std::uint8_t end, float progress)
	{
		return static_cast<std::uint8_t>(glm::mix(static_cast<float>(start), static_cast<float>(end), progress) + 0.5f);
	}

	Color Mix(const Color& start, const Color& end, float progress)
	{
		return { Mix(start.r, end.r, progress), Mix(start.g, end.g, progress), Mix(start.b, end.b, progress), Mix(start.a, end.a, progress) };
	}
}

void ParticleComponent::Update()
{
	const float deltaTime{ Time::GetInstance().GetDelta() };
	for (Particle& particle : m_Particles)
	{
		particle.Age += deltaTime;
		particle.Velocity += m_Style.Acceleration * deltaTime;
		particle.Position += particle.Velocity * deltaTime;
	}
	std::erase_if(m_Particles, [](const Particle& particle) { return particle.Age >= particle.Life; });

	if (!m_IsPlaying) return;

	m_NewParticles += m_Style.Rate * deltaTime;
	for (; m_NewParticles >= 1.f; m_NewParticles -= 1.f)
		AddParticle();
}

void ParticleComponent::Render() const
{
	Render(false);
}

void ParticleComponent::RenderOwnLight() const
{
	if (m_Style.IsGlowing)
		Render(true);
}

void ParticleComponent::Render(bool isLight) const
{
	const auto& renderer{ Renderer::GetInstance() };
	for (const Particle& particle : m_Particles)
	{
		const float progress{ particle.Age / particle.Life };
		const float size{ glm::mix(m_Style.StartSize, m_Style.EndSize, progress) };
		const int pixels{ glm::max(1, static_cast<int>(size + 0.5f)) };
		constexpr float swaySpeed{ 3.f };
		const float sway{ m_Style.Sway * std::sin(particle.Age * swaySpeed + static_cast<float>(particle.Look)) };
		const glm::ivec2 topLeft{ glm::floor(particle.Position - size / 2.f + glm::vec2{ sway, 0.f }) };

		// On the picture with the light, white means as bright as it was drawn
		Color color{ GetColor(particle) };
		if (isLight)
			color = { 255, 255, 255, color.a };
		renderer.RenderRect({ topLeft.x, topLeft.y, pixels, pixels }, color);
	}
}

Color ParticleComponent::GetColor(const Particle& particle) const
{
	Color color{ Mix(m_Style.StartColor, m_Style.EndColor, particle.Age / particle.Life) };
	if (!m_Style.Colors.empty())
	{
		const Color& own{ m_Style.Colors[particle.Look % m_Style.Colors.size()] };
		color = { own.r, own.g, own.b, color.a };
	}
	return color;
}

void ParticleComponent::Burst(int count)
{
	for (int i{}; i < count; ++i)
		AddParticle();
}

void ParticleComponent::AddParticle()
{
	const glm::vec2 offset{ GetRandom(m_Style.Area.x / 2.f), GetRandom(m_Style.Area.y / 2.f) };
	const glm::vec2 extraVelocity{ GetRandom(m_Style.Spread.x), GetRandom(m_Style.Spread.y) };
	m_Particles.push_back({ m_pOwner->GetTransform()->GetWorldPosition() + offset, m_Style.Velocity + extraVelocity, 0.f,
		m_Style.Life * (1.f + GetRandom(1.f / 3.f)), std::uniform_int_distribution{ 0, 999 }(m_Random) });
}

// To both sides of 0
float ParticleComponent::GetRandom(float furthest)
{
	return std::uniform_real_distribution{ -1.f, 1.f }(m_Random) * furthest;
}

void ParticleComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("playing", m_IsPlaying);
	properties.Add("rate", m_Style.Rate);
	properties.Add("life", m_Style.Life);
	properties.Add("area", m_Style.Area);
	properties.Add("velocity", m_Style.Velocity);
	properties.Add("spread", m_Style.Spread);
	properties.Add("acceleration", m_Style.Acceleration);
	properties.Add("start_size", m_Style.StartSize);
	properties.Add("end_size", m_Style.EndSize);
	properties.Add("start_color", m_Style.StartColor);
	properties.Add("end_color", m_Style.EndColor);
	properties.Add("sway", m_Style.Sway);
	properties.Add("glowing", m_Style.IsGlowing);
}
