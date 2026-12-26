#include "Tyche/Effects/RainComponent.h"

#include <algorithm>

#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/PropertyList.h"

using namespace tyche;

namespace
{
	constexpr float g_MinSpeed{ 240.f };
	constexpr float g_MaxSpeed{ 420.f };
	constexpr float g_Wind{ -0.22f }; // Pixels to the side for every pixel down
	constexpr float g_SplashDuration{ 0.27f };
}

void RainComponent::Start(const FloatRect& ground, int dropCount)
{
	m_Ground = ground;
	m_IsRaining = true;
	m_Drops.resize(dropCount);

	for (Drop& drop : m_Drops)
	{
		Respawn(drop);
		drop.y = GetRandom(0.f, drop.groundY); // Start in the middle of a shower
	}
}

void RainComponent::Update()
{
	const float deltaTime{ Time::GetInstance().GetDelta() };

	for (Drop& drop : m_Drops)
	{
		if (drop.y < drop.groundY)
		{
			drop.y += drop.speed * deltaTime;
			drop.x += drop.speed * g_Wind * deltaTime;
			continue;
		}

		drop.splashTime += deltaTime;
		if (m_IsRaining && drop.splashTime >= g_SplashDuration)
			Respawn(drop);
	}

	if (!m_IsRaining)
		std::erase_if(m_Drops, [](const Drop& drop) { return drop.splashTime >= g_SplashDuration; });
}

void RainComponent::Render() const
{
	constexpr Color nearColor{ 200, 235, 255, 140 };
	constexpr Color farColor{ 140, 150, 220, 115 };
	const auto& renderer{ Renderer::GetInstance() };

	for (const Drop& drop : m_Drops)
	{
		const bool isNear{ drop.speed > (g_MinSpeed + g_MaxSpeed) / 2.f };
		const int x{ static_cast<int>(drop.x) };

		if (drop.y < drop.groundY)
		{
			renderer.RenderRect({ x, static_cast<int>(drop.y), 1, isNear ? 5 : 3 }, isNear ? nearColor : farColor);
			continue;
		}

		// Two pixels that hop away from each other
		const int spread{ static_cast<int>(drop.splashTime / g_SplashDuration * 3.f) };
		const int y{ static_cast<int>(drop.groundY) - (spread == 1 ? 1 : 0) };
		renderer.RenderRect({ x - spread, y, 1, 1 }, nearColor);
		renderer.RenderRect({ x + spread, y, 1, 1 }, nearColor);
	}
}

void RainComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("ground", m_Ground, [this](const FloatRect& ground) { Start(ground, static_cast<int>(m_Drops.size())); });
	properties.Add("drops", static_cast<int>(m_Drops.size()), [this](int dropCount) { Start(m_Ground, std::max(dropCount, 0)); });
}

void RainComponent::Respawn(Drop& drop)
{
	drop.groundY = GetRandom(m_Ground.y, m_Ground.y + m_Ground.h);
	drop.speed = GetRandom(g_MinSpeed, g_MaxSpeed);
	drop.y = 0.f;
	drop.splashTime = 0.f;

	// Start further along, so that the wind blows it onto the ground
	drop.x = GetRandom(m_Ground.x, m_Ground.x + m_Ground.w) - drop.groundY * g_Wind;
}

float RainComponent::GetRandom(float min, float max)
{
	return std::uniform_real_distribution{ min, max }(m_Random);
}
