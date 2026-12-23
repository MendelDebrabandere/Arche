#include "Arche/Core/Timer.h"
#include "Arche/Effects/ParticleComponent.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/Scene.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	constexpr Color g_Black{ 0, 0, 0, 255 };
	constexpr Color g_Red{ 255, 0, 0, 255 };

	ParticleComponent* AddParticles(Scene& scene, const ParticleStyle& style)
	{
		GameObject* pObject{ scene.CreateGameObject() };
		pObject->GetTransform()->SetLocalPosition(20.f, 20.f);
		const auto pParticles{ pObject->AddComponent<ParticleComponent>() };
		pParticles->SetStyle(style);
		return pParticles;
	}

	void Play(Scene& scene, float seconds)
	{
		constexpr float frameTime{ 0.01f };
		for (float time{}; time < seconds; time += frameTime)
		{
			Time::GetInstance().Advance(frameTime);
			scene.Update();
		}
	}

	Color RenderPixel(const Scene& scene, int x, int y)
	{
		Renderer::GetInstance().SetBackgroundColor(g_Black);
		Renderer::GetInstance().Clear();
		scene.Render();
		return GetPixel(x, y);
	}
}

TEST("Particles appear at their own pace, and disappear again")
{
	Scene scene{ "test" };
	const auto pParticles{ AddParticles(scene, { .Rate = 20.f, .Life = 1.f }) };

	Play(scene, 0.5f);
	CHECK(pParticles->GetCount() >= 9 && pParticles->GetCount() <= 11);

	// As many appear as disappear
	Play(scene, 5.f);
	CHECK(pParticles->GetCount() >= 14 && pParticles->GetCount() <= 26);

	pParticles->SetPlaying(false);
	Play(scene, 0.1f);
	CHECK(pParticles->GetCount() > 0);
	Play(scene, 1.4f);
	CHECK(pParticles->GetCount() == 0);
}

TEST("A burst of particles stays behind when the object moves on")
{
	Scene scene{ "test" };
	const auto pParticles{ AddParticles(scene, { .Rate = 0.f, .Life = 3.f, .Velocity = { 10.f, 0.f }, .StartSize = 4.f, .EndSize = 4.f, .StartColor = g_Red, .EndColor = g_Red }) };

	pParticles->Burst(50);
	CHECK(pParticles->GetCount() == 50);
	CHECK(IsColor(RenderPixel(scene, 20, 20), g_Red));

	pParticles->GetOwner()->GetTransform()->SetLocalPosition(100.f, 100.f);
	Play(scene, 1.f);
	CHECK(IsColor(RenderPixel(scene, 20, 20), g_Black));
	CHECK(IsColor(RenderPixel(scene, 30, 20), g_Red));
}

TEST("Glowing particles stay bright in the dark")
{
	Scene scene{ "test" };
	scene.SetAmbientLight(g_Black);
	ParticleStyle style{ .Rate = 0.f, .StartSize = 4.f, .StartColor = g_Red };
	const auto pParticles{ AddParticles(scene, style) };
	pParticles->Burst(1);
	CHECK(IsColor(RenderPixel(scene, 20, 20), g_Black));

	style.IsGlowing = true;
	pParticles->SetStyle(style);
	CHECK(IsColor(RenderPixel(scene, 20, 20), g_Red));
}
