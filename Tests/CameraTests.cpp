#include <cmath>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Core/Timer.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Rendering/TextureComponent.h"
#include "Tyche/Scene/CameraComponent.h"
#include "Tyche/Scene/Scene.h"
#include "Test.h"

using namespace tyche;
using namespace test;

namespace
{
	constexpr Color g_Black{ 0, 0, 0, 255 };
	constexpr Color g_Red{ 255, 0, 0, 255 };
	constexpr Color g_White{ 255, 255, 255, 255 };

	void Play(Scene& scene, float seconds)
	{
		constexpr float frameTime{ 0.01f };
		for (float time{}; time < seconds; time += frameTime)
		{
			Time::GetInstance().Advance(frameTime);
			scene.Update();
		}
	}

	void Render(const Scene& scene)
	{
		Renderer::GetInstance().SetBackgroundColor(g_Black);
		Renderer::GetInstance().Clear();
		scene.Render();
	}

	GameObject* AddPicture(Scene& scene, const std::string& file, const glm::ivec2& size, const Color& color, const glm::vec2& position)
	{
		WriteImage(file, size, [color](int, int) { return color; });
		GameObject* pPicture{ scene.CreateGameObject() };
		pPicture->GetTransform()->SetLocalPosition(position);
		pPicture->AddComponent<TextureComponent>()->SetTexture(ResourceManager::GetInstance().LoadTexture(file));
		return pPicture;
	}
}

// The screen of the tests is 160 by 90

TEST("The camera catches up in whole pixels")
{
	Scene scene{ "test" };
	GameObject* pObject{ scene.CreateGameObject() };
	pObject->GetTransform()->SetLocalPosition(80.f, 45.f);
	const auto pCamera{ pObject->AddComponent<CameraComponent>() };
	pCamera->SetWorldSize({ 1000.f, 90.f });
	pCamera->SetSpeed(5.f);
	Play(scene, 0.01f);

	pObject->GetTransform()->SetLocalPosition(280.25f, 45.f);
	Play(scene, 0.2f);
	const float x{ scene.GetCamera().GetPosition().x };
	CHECK(x > 100.f && x < 180.f);
	CHECK(IsNear(x - std::floor(x), 0.25f)); // The same part of a pixel as what it follows

	Play(scene, 3.f);
	CHECK(IsNear(scene.GetCamera().GetPosition(), { 200.25f, 0.f }));
}

TEST("The camera zooms in on a position, but not on the interface")
{
	Scene scene{ "test" };
	AddPicture(scene, "zoom_red.png", { 10, 10 }, g_Red, { 75.f, 40.f });
	AddPicture(scene, "zoom_white.png", { 4, 4 }, g_White, { 0.f, 0.f })->SetRenderLayer(RenderLayer::Interface);

	scene.GetCamera().ZoomTo(2.f, { 80.f, 45.f }, 0.5f);
	CHECK(scene.GetCamera().IsZooming());
	Render(scene);
	CHECK(IsColor(GetPixel(72, 45), g_Black));

	Play(scene, 0.6f);
	CHECK(!scene.GetCamera().IsZooming());
	Render(scene);
	CHECK(IsColor(GetPixel(72, 45), g_Red));
	CHECK(IsColor(GetPixel(68, 45), g_Black));
	CHECK(IsColor(GetPixel(3, 3), g_White));
	CHECK(IsColor(GetPixel(5, 5), g_Black));

	scene.GetCamera().ZoomOut(0.f);
	Render(scene);
	CHECK(IsColor(GetPixel(72, 45), g_Black));
}

TEST("Zooming in works together with light")
{
	Scene scene{ "test" };
	scene.SetAmbientLight({ 128, 128, 128, 255 });
	AddPicture(scene, "zoom_red.png", { 10, 10 }, g_Red, { 75.f, 40.f });
	scene.GetCamera().ZoomTo(2.f, { 80.f, 45.f }, 0.f);

	Render(scene);
	CHECK(IsColor(GetPixel(72, 45), { 128, 0, 0, 255 }));
}

TEST("The camera never shows anything outside of the picture, also when it shakes")
{
	Scene scene{ "test" };
	AddPicture(scene, "zoom_everything.png", { 160, 90 }, g_Red, {});
	Camera& camera{ scene.GetCamera() };
	camera.ZoomTo(1.5f, { 0.f, 0.f }, 0.3f);
	camera.Shake(4.f, 0.5f);

	bool hasMoved{};
	bool isFilled{ true };
	glm::vec2 lastCenter{ camera.GetView({ 160.f, 90.f }).Center };
	for (int i{}; i < 60; ++i)
	{
		Play(scene, 0.01f);
		Render(scene);
		isFilled = isFilled && IsColor(GetPixel(0, 0), g_Red) && IsColor(GetPixel(159, 89), g_Red) && IsColor(GetPixel(0, 89), g_Red);
		hasMoved = hasMoved || !IsNear(lastCenter, camera.GetView({ 160.f, 90.f }).Center, 1.f);
	}
	CHECK(isFilled);
	CHECK(hasMoved);

	camera.ZoomOut(0.f);
	CHECK(IsNear(camera.GetView({ 160.f, 90.f }).Zoom, 1.f));
}
