#include <string>
#include <vector>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/Timer.h"
#include "Arche/Effects/FadeComponent.h"
#include "Arche/Effects/ReflectionComponent.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Text/BitmapFont.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	constexpr SDL_Color g_Black{ 0, 0, 0, 255 };
	constexpr SDL_Color g_Red{ 255, 0, 0, 255 };
	constexpr SDL_Color g_Green{ 0, 255, 0, 255 };
	constexpr SDL_Color g_Blue{ 0, 0, 255, 255 };

	class RectComponent final : public Component
	{
	public:
		SDL_Color Color{};

		void Render() const override
		{
			const glm::ivec2 position{ m_pOwner->GetTransform()->GetWorldPosition() };
			Renderer::GetInstance().RenderRect({ position.x, position.y, 10, 10 }, Color);
		}
	};

	GameObject* AddRect(Scene& scene, const glm::vec2& position, const SDL_Color& color, RenderLayer layer)
	{
		GameObject* pRect{ scene.CreateGameObject() };
		pRect->GetTransform()->SetLocalPosition(position);
		pRect->SetRenderLayer(layer);
		pRect->AddComponent<RectComponent>()->Color = color;
		return pRect;
	}

	void Update(Scene& scene, float seconds)
	{
		Time::GetInstance().Advance(seconds);
		scene.Update();
	}
}

TEST("Layers and depth decide what is in front")
{
	Scene scene{ "test" };
	AddRect(scene, { 0.f, 0.f }, g_Green, RenderLayer::Foreground);
	AddRect(scene, { 0.f, 5.f }, g_Red, RenderLayer::World);
	AddRect(scene, { 0.f, 2.f }, g_Blue, RenderLayer::World);
	scene.Render();

	CHECK(IsColor(GetPixel(5, 5), g_Green));
	CHECK(IsColor(GetPixel(5, 11), g_Red));
	CHECK(IsColor(GetPixel(5, 14), g_Red));
}

TEST("The camera moves the world, but not the interface")
{
	Scene scene{ "test" };
	AddRect(scene, { 50.f, 0.f }, g_Red, RenderLayer::World);
	AddRect(scene, { 50.f, 20.f }, g_Green, RenderLayer::Interface);
	AddRect(scene, { 50.f, 40.f }, g_Blue, RenderLayer::Background)->SetScrollFactor(0.5f);
	scene.SetCameraPosition({ 20.f, 0.f });
	scene.Render();

	CHECK(IsColor(GetPixel(30, 5), g_Red) && IsColor(GetPixel(29, 5), g_Black));
	CHECK(IsColor(GetPixel(50, 25), g_Green) && IsColor(GetPixel(49, 25), g_Black));
	CHECK(IsColor(GetPixel(40, 45), g_Blue) && IsColor(GetPixel(39, 45), g_Black));
}

TEST("A sprite plays its frames in order and starts again")
{
	WriteImage("frames.png", { 40, 20 }, [](int, int) { return g_Red; });
	Scene scene{ "test" };
	const auto pSprite{ scene.CreateGameObject()->AddComponent<SpriteComponent>() };
	pSprite->SetTexture("frames.png");
	CHECK(pSprite->GetSize() == glm::vec2(40.f, 20.f));

	pSprite->Play({ .Rows = 2, .Columns = 4, .FirstFrame = 3, .FrameCount = 3, .FrameTime = 0.04f });
	for (const int frame : { 3, 4, 5, 3 })
	{
		CHECK(pSprite->GetFrame().x == frame % 4 * 10 && pSprite->GetFrame().y == frame / 4 * 10);
		Update(scene, 0.041f);
	}
}

TEST("An animation that plays once goes back to the one before it")
{
	WriteImage("frames.png", { 40, 10 }, [](int, int) { return g_Red; });
	Scene scene{ "test" };
	const auto pSprite{ scene.CreateGameObject()->AddComponent<SpriteComponent>() };
	pSprite->SetTexture("frames.png");
	pSprite->Play({ .Columns = 4, .FrameCount = 1, .FrameTime = 0.04f });
	pSprite->SetPaused(true);

	pSprite->PlayOnce({ .Columns = 4, .FirstFrame = 2, .FrameCount = 2, .FrameTime = 0.04f });
	CHECK(pSprite->IsPlayingOnce() && pSprite->GetFrame().x == 20);
	Update(scene, 0.041f);
	CHECK(pSprite->IsPlayingOnce() && pSprite->GetFrame().x == 30);
	Update(scene, 0.041f);
	CHECK(!pSprite->IsPlayingOnce() && pSprite->GetFrame().x == 0);
}

TEST("A fade darkens everything, and knows when it is done")
{
	Scene scene{ "test" };
	AddRect(scene, {}, g_Red, RenderLayer::World);
	GameObject* pObject{ scene.CreateGameObject() };
	pObject->SetRenderLayer(RenderLayer::Interface);
	const auto pFade{ pObject->AddComponent<FadeComponent>() };

	pFade->FadeTo(1.f, 0.1f);
	Update(scene, 0.05f);
	CHECK(!pFade->IsDone());
	scene.Render();
	const Uint8 halfway{ GetPixel(5, 5).r };
	CHECK(halfway > 100 && halfway < 150);

	Update(scene, 0.05f);
	Update(scene, 0.05f);
	CHECK(pFade->IsDone());
	scene.Render();
	CHECK(IsColor(GetPixel(5, 5), g_Black));

	pFade->FadeTo(0.f, 0.f);
	CHECK(pFade->IsDone());
}

namespace
{
	// Red on the left and blue on the right, standing on y = 20 above a wet surface
	SpriteComponent* AddReflectedSprite(Scene& scene)
	{
		WriteImage("two_colors.png", { 10, 10 }, [](int x, int) { return x < 5 ? g_Red : g_Blue; });
		GameObject* pObject{ scene.CreateGameObject() };
		pObject->GetTransform()->SetLocalPosition(40.f, 20.f);

		const auto pReflection{ pObject->AddComponent<ReflectionComponent>() };
		pReflection->SetSurface({ 0, 0, 160, 90 });
		pReflection->SetStrength(1.f);
		pReflection->SetRippleWidth(0.f);

		const auto pSprite{ pObject->AddComponent<SpriteComponent>() };
		pSprite->SetTexture("two_colors.png");
		pSprite->SetRenderOffset({ 0.f, -10.f });
		return pSprite;
	}
}

TEST("A reflection mirrors the sprite below its feet")
{
	Scene scene{ "test" };
	AddReflectedSprite(scene);
	scene.Render();
	CHECK(IsColor(GetPixel(42, 15), g_Red) && IsColor(GetPixel(47, 15), g_Blue));
	CHECK(IsColor(GetPixel(42, 20), g_Red) && IsColor(GetPixel(47, 20), g_Blue));
	CHECK(IsColor(GetPixel(42, 31), g_Black));
}

TEST("A reflection turns around with its sprite, and hides with it")
{
	Scene scene{ "test" };
	const auto pSprite{ AddReflectedSprite(scene) };
	pSprite->SetFlipped(true);
	scene.Render();
	CHECK(IsColor(GetPixel(42, 15), g_Blue));
	CHECK(IsColor(GetPixel(42, 20), g_Blue));

	Renderer::GetInstance().Clear();
	pSprite->SetVisible(false);
	scene.Render();
	CHECK(IsColor(GetPixel(42, 15), g_Black));
	CHECK(IsColor(GetPixel(42, 20), g_Black));
}

TEST("A reflection stays inside the wet surface")
{
	Scene scene{ "test" };
	const auto pSprite{ AddReflectedSprite(scene) };
	pSprite->GetOwner()->GetComponent<ReflectionComponent>()->SetSurface({ 42, 0, 5, 90 });
	scene.Render();
	CHECK(IsColor(GetPixel(41, 20), g_Black) && IsColor(GetPixel(42, 20), g_Red));
	CHECK(IsColor(GetPixel(46, 20), g_Blue) && IsColor(GetPixel(47, 20), g_Black));

	Renderer::GetInstance().Clear();
	pSprite->SetFlipped(true);
	scene.Render();
	CHECK(IsColor(GetPixel(42, 20), g_Blue) && IsColor(GetPixel(45, 20), g_Red));

	Renderer::GetInstance().Clear();
	pSprite->GetOwner()->GetComponent<ReflectionComponent>()->SetSurface({ 100, 0, 5, 90 });
	scene.Render();
	CHECK(IsColor(GetPixel(42, 20), g_Black) && IsColor(GetPixel(100, 20), g_Black));
}

TEST("A pixel font measures its letters and wraps its lines")
{
	// Cells of 6 by 8. The letter A is 4 pixels wide, and all others are 2.
	WriteImage("font.png", { 96, 48 }, [](int x, int y)
		{
			const bool isA{ x / 6 == ('A' - ' ') % 16 && y / 8 == ('A' - ' ') / 16 };
			const int width{ isA ? 4 : 2 };
			return SDL_Color{ 255, 255, 255, static_cast<Uint8>(x % 6 < width ? 255 : 0) };
		});
	const auto pFont{ ResourceManager::GetInstance().LoadBitmapFont("font.png") };

	CHECK(pFont->GetHeight() == 8);
	CHECK(pFont->GetWidth("") == 0);
	CHECK(pFont->GetWidth("AB") == 8);
	CHECK(pFont->GetWidth("\xC3") == pFont->GetWidth("?"));

	CHECK((pFont->Wrap("bb bb  bb", 16) == std::vector<std::string>{ "bb bb", "bb" }));
	CHECK((pFont->Wrap("b bbbbbbbbbb b", 16) == std::vector<std::string>{ "b", "bbbbbbbbbb", "b" }));
	CHECK(pFont->Wrap("", 16).empty());

	pFont->Render("A", { 10.f, 10.f }, g_Green, 2);
	CHECK(IsColor(GetPixel(17, 25), g_Green));
	CHECK(IsColor(GetPixel(18, 25), g_Black));
}
