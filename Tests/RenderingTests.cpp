#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/Timer.h"
#include "Arche/Effects/EmoteComponent.h"
#include "Arche/Effects/FadeComponent.h"
#include "Arche/Effects/LightComponent.h"
#include "Arche/Physics/ColliderComponent.h"
#include "Arche/Effects/ReflectionComponent.h"
#include "Arche/Rendering/RenderOffset.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Rendering/Texture2D.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Text/BitmapFont.h"
#include "Test.h"

using namespace arche;
using namespace test;

namespace
{
	constexpr Color g_Black{ 0, 0, 0, 255 };
	constexpr Color g_Red{ 255, 0, 0, 255 };
	constexpr Color g_Green{ 0, 255, 0, 255 };
	constexpr Color g_Blue{ 0, 0, 255, 255 };

	class RectComponent final : public Component
	{
	public:
		arche::Color Color{};

		void Render() const override
		{
			const glm::ivec2 position{ m_pOwner->GetTransform()->GetWorldPosition() };
			Renderer::GetInstance().RenderRect({ position.x, position.y, 10, 10 }, Color);
		}
	};

	GameObject* AddRect(Scene& scene, const glm::vec2& position, const Color& color, RenderLayer layer)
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
	scene.GetCamera().SetPosition({ 20.f, 0.f });
	scene.Render();

	CHECK(IsColor(GetPixel(30, 5), g_Red) && IsColor(GetPixel(29, 5), g_Black));
	CHECK(IsColor(GetPixel(50, 25), g_Green) && IsColor(GetPixel(49, 25), g_Black));
	CHECK(IsColor(GetPixel(40, 45), g_Blue) && IsColor(GetPixel(39, 45), g_Black));
}

TEST("The interface can be hidden, to see only the place itself")
{
	Scene scene{ "test" };
	AddRect(scene, {}, g_Red, RenderLayer::World);
	AddRect(scene, {}, g_Green, RenderLayer::Interface);

	scene.SetInterfaceVisible(false);
	scene.Render();
	CHECK(IsColor(GetPixel(5, 5), g_Red));

	scene.SetInterfaceVisible(true);
	scene.Render();
	CHECK(IsColor(GetPixel(5, 5), g_Green));
}

TEST("Everything that is drawn during an offset moves along")
{
	const auto& renderer{ Renderer::GetInstance() };
	renderer.Clear();
	{
		const RenderOffset offset{ { 30.f, 20.f } };
		renderer.RenderRect({ 0, 0, 10, 10 }, g_Red);
	}
	renderer.RenderRect({ 0, 0, 10, 10 }, g_Blue);
	CHECK(GetPixel(35, 25) == g_Red);
	CHECK(GetPixel(5, 5) == g_Blue);
}

TEST("A texture that is narrower stays in the same place")
{
	WriteImage("card.png", { 20, 10 }, [](int, int) { return g_Red; });
	const auto pCard{ ResourceManager::GetInstance().LoadTexture("card.png") };
	const auto& renderer{ Renderer::GetInstance() };
	Renderer::GetInstance().SetBackgroundColor(g_Black);
	renderer.Clear();
	renderer.RenderTexture(*pCard, { 40.f, 20.f }, { .Width = 0.5f });
	CHECK(GetPixel(42, 25) == g_Black);
	CHECK(GetPixel(50, 25) == g_Red);
	CHECK(GetPixel(57, 25) == g_Black);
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
	const std::uint8_t halfway{ GetPixel(5, 5).r };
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

TEST("A fade can close in the shape of a picture")
{
	// The left half is dark, so it closes first
	WriteImage("wipe.png", { 160, 90 }, [](int x, int) { return x < 80 ? Color{ 50, 50, 50, 255 } : Color{ 200, 200, 200, 255 }; });

	Scene scene{ "test" };
	GameObject* pObject{ scene.CreateGameObject() };
	const auto pFade{ pObject->AddComponent<FadeComponent>() };
	pFade->SetPattern("wipe.png");

	const auto isBlack = [&](float darkness, int x)
		{
			Renderer::GetInstance().RenderRect({ 0, 0, 160, 90 }, g_Red);
			pFade->FadeTo(darkness, 0.f);
			scene.Render();
			return IsColor(GetPixel(x, 40), { 0, 0, 0, 255 });
		};
	CHECK(!isBlack(0.f, 40));
	CHECK(isBlack(0.5f, 40));
	CHECK(!isBlack(0.5f, 120));
	CHECK(isBlack(1.f, 120));

	pFade->SetPattern("");
	CHECK(!isBlack(0.5f, 40));
}

TEST("The light of a scene changes slowly")
{
	Scene scene{ "test" };
	scene.SetAmbientLight({ 200, 100, 0, 255 });
	scene.SetAmbientLight({ 100, 200, 0, 255 }, 0.1f);

	const auto play = [&scene](int frames)
		{
			for (int i{}; i < frames; ++i)
			{
				Time::GetInstance().Advance(0.01f);
				scene.Update();
			}
		};
	play(5);
	CHECK(IsColor(scene.GetAmbientLight(), { 150, 150, 0, 255 }));
	play(10);
	CHECK(scene.GetAmbientLight() == Color(100, 200, 0, 255));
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
			return Color{ 255, 255, 255, static_cast<std::uint8_t>(x % 6 < width ? 255 : 0) };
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

TEST("Lamps only light what is around them, and never the interface")
{
	Scene scene{ "test" };
	for (const float x : { 0.f, 40.f, 100.f, 120.f })
		AddRect(scene, { x, 40.f }, { 200, 200, 200, 255 }, x == 120.f ? RenderLayer::Interface : RenderLayer::World);

	GameObject* pPost{ scene.CreateGameObject() };
	pPost->GetTransform()->SetLocalPosition(40.f, 0.f);
	GameObject* pLamp{ pPost->CreateGameObject() };
	pLamp->GetTransform()->SetLocalPosition(5.f, 45.f);
	const auto pLight{ pLamp->AddComponent<LightComponent>() };
	pLight->SetSize({ 60.f, 60.f });
	pLight->SetColor({ 255, 0, 0, 255 });

	const auto isNear = [](int value, int expected) { return std::abs(value - expected) <= 6; };
	const auto render = [&]
		{
			Renderer::GetInstance().Clear();
			scene.Render();
		};

	// Without darkness, a lamp makes no difference
	render();
	CHECK(IsColor(GetPixel(45, 45), { 200, 200, 200, 255 }));

	scene.SetAmbientLight({ 102, 102, 102, 255 });
	render();
	CHECK(isNear(GetPixel(105, 45).r, 80) && isNear(GetPixel(105, 45).g, 80));
	CHECK(isNear(GetPixel(45, 45).r, 200) && isNear(GetPixel(45, 45).g, 80));
	CHECK(IsColor(GetPixel(125, 45), { 200, 200, 200, 255 }));

	// It moves along with the camera and its parent, and goes out with it
	scene.GetCamera().SetPosition({ 20.f, 0.f });
	render();
	CHECK(isNear(GetPixel(25, 45).r, 200) && isNear(GetPixel(85, 45).r, 80));
	scene.GetCamera().SetPosition({});
	pPost->GetTransform()->SetLocalPosition(100.f, 0.f);
	render();
	CHECK(isNear(GetPixel(105, 45).r, 200) && isNear(GetPixel(45, 45).r, 80));
	pPost->SetVisible(false);
	render();
	CHECK(isNear(GetPixel(105, 45).r, 80));
}

TEST("A light can hang in the air, and flicker")
{
	Scene scene{ "test" };
	GameObject* pLamp{ scene.CreateGameObject() };
	pLamp->GetTransform()->SetLocalPosition(50.f, 50.f);
	const auto pLight{ pLamp->AddComponent<LightComponent>() };
	pLight->SetGlow(0.5f);
	scene.Render();
	const int steady{ GetPixel(50, 50).r };
	CHECK(steady > 110 && steady < 140);
	CHECK(IsColor(GetPixel(50, 80), g_Black));

	pLight->SetFlicker(0.5f);
	int darkest{ 255 };
	int lightest{};
	for (int i{}; i < 100; ++i)
	{
		Update(scene, 0.05f);
		Renderer::GetInstance().Clear();
		scene.Render();
		darkest = std::min<int>(darkest, GetPixel(50, 50).r);
		lightest = std::max<int>(lightest, GetPixel(50, 50).r);
	}
	CHECK(darkest >= steady / 2 - 3 && darkest < steady * 2 / 3);
	CHECK(lightest <= steady && lightest > steady * 5 / 6);
}

TEST("The bright parts of a picture can stay bright in the dark")
{
	WriteImage("window.png", { 20, 20 }, [](int x, int) { return x < 10 ? Color{ 255, 255, 255, 255 } : Color{ 50, 50, 50, 255 }; });

	Scene scene{ "test" };
	scene.SetAmbientLight({ 51, 51, 51, 255 });
	GameObject* pHouse{ scene.CreateGameObject() };
	const auto pReflection{ pHouse->AddComponent<ReflectionComponent>() };
	pReflection->SetSurface({ 0, 20, 20, 20 });
	pReflection->SetStrength(1.f);
	pReflection->SetRippleWidth(0.f);
	const auto pSprite{ pHouse->AddComponent<SpriteComponent>() };
	pSprite->SetTexture("window.png");
	pSprite->SetRenderOffset({ 0.f, -20.f });
	pHouse->GetTransform()->SetLocalPosition(0.f, 20.f);

	scene.Render();
	CHECK(GetPixel(5, 5).r < 60 && GetPixel(5, 20).r < 60);

	pSprite->SetOwnLight(1.f);
	Renderer::GetInstance().Clear();
	scene.Render();
	CHECK(GetPixel(5, 5).r > 250 && GetPixel(5, 20).r > 240);
	CHECK(GetPixel(15, 5).r < 25);
}

TEST("Nobody is see-through in front of something bright")
{
	WriteImage("bright_wall.png", { 20, 20 }, [](int, int) { return Color{ 255, 255, 255, 255 }; });
	WriteImage("person.png", { 20, 10 }, [](int x, int) { return x < 10 ? Color{ 200, 200, 200, 255 } : Color{}; });

	Scene scene{ "test" };
	scene.SetAmbientLight({ 102, 102, 102, 255 });
	const auto addSprite = [&scene](const std::string& file)
		{
			const auto pSprite{ scene.CreateGameObject()->AddComponent<SpriteComponent>() };
			pSprite->SetTexture(file);
			return pSprite;
		};
	addSprite("bright_wall.png")->SetOwnLight(1.f);
	addSprite("person.png");
	scene.Render();

	CHECK(std::abs(GetPixel(5, 5).r - 80) <= 2);
	CHECK(GetPixel(15, 5).r == 255); // Next to the person
	CHECK(GetPixel(5, 15).r == 255);
}

TEST("A lamp with shadows doesn't shine through a wall, and other lamps still light that part")
{
	Scene scene{ "test" };
	scene.SetAmbientLight({ 0, 0, 0, 255 });
	const auto addLight = [&scene](const glm::vec2& position)
		{
			GameObject* pLamp{ scene.CreateGameObject() };
			pLamp->GetTransform()->SetLocalPosition(position);
			const auto pLight{ pLamp->AddComponent<LightComponent>() };
			pLight->SetSize({ 100.f, 100.f });
			return pLight;
		};
	const auto pLight{ addLight({ 40.f, 45.f }) };

	GameObject* pWall{ scene.CreateGameObject() };
	pWall->GetTransform()->SetLocalPosition(50.f, 40.f);
	const auto pCollider{ pWall->AddComponent<ColliderComponent>() };
	pCollider->SetSize({ 5.f, 10.f });

	const auto render = [&scene](int x, int y)
		{
			auto& renderer{ Renderer::GetInstance() };
			renderer.SetBackgroundColor({ 255, 255, 255, 255 });
			renderer.Clear();
			scene.Render();
			return GetPixel(x, y).r;
		};
	const int lit{ render(65, 45) };
	CHECK(lit > 100);

	pLight->SetShadows(1.f);
	CHECK(render(65, 45) == lit); // Not everything blocks light
	pCollider->SetBlockingLight(true);
	CHECK(render(65, 45) == 0);
	CHECK(render(52, 45) > 100); // The wall itself
	CHECK(render(40, 65) > 100); // Next to it
	CHECK(render(15, 45) > 100);

	pLight->SetShadows(0.5f);
	const int half{ render(65, 45) };
	CHECK(half > lit / 2 - 5 && half < lit / 2 + 5);

	// Two walls against each other look like one, so the second one is lit too
	pLight->SetShadows(1.f);
	GameObject* pSecondWall{ scene.CreateGameObject() };
	pSecondWall->GetTransform()->SetLocalPosition(55.f, 30.f);
	const auto pSecondCollider{ pSecondWall->AddComponent<ColliderComponent>() };
	pSecondCollider->SetSize({ 5.f, 30.f });
	pSecondCollider->SetBlockingLight(true);
	CHECK(render(57, 45) > 100);
	CHECK(render(65, 45) == 0);
	pSecondCollider->SetBlockingLight(false);

	addLight({ 90.f, 45.f })->SetShadows(1.f);
	CHECK(render(65, 45) > 100);

	// Someone who carries the lamp isn't in the way of it
	pLight->GetOwner()->GetTransform()->SetLocalPosition(52.f, 45.f);
	CHECK(render(40, 45) > 100);
}

TEST("An emote pops up above someone, and goes away again")
{
	Scene scene{ "test" };
	// The first one is red, and the second one is blue
	WriteImage("emotes.png", { 16, 8 }, [](int x, int) { return x < 8 ? Color{ 255, 0, 0, 255 } : Color{ 0, 0, 255, 255 }; });
	GameObject* pObject{ scene.CreateGameObject() };
	pObject->GetTransform()->SetLocalPosition(20.f, 30.f);
	const auto pEmote{ pObject->AddComponent<EmoteComponent>() };
	pEmote->SetHeight(10.f);
	pEmote->SetTexture("emotes.png", 2);

	const auto renderPixel = [&scene]
		{
			Renderer::GetInstance().SetBackgroundColor({ 0, 0, 0, 255 });
			Renderer::GetInstance().Clear();
			scene.Render();
			return GetPixel(20, 16);
		};
	const auto play = [&scene](float seconds)
		{
			for (float time{}; time < seconds; time += 0.01f)
			{
				Time::GetInstance().Advance(0.01f);
				scene.Update();
			}
		};

	CHECK(IsColor(renderPixel(), { 0, 0, 0, 255 }));
	pEmote->Show(1, 1.f);
	play(0.5f);
	CHECK(IsColor(renderPixel(), { 0, 0, 255, 255 }));
	play(0.6f);
	CHECK(!pEmote->IsShown());
	CHECK(IsColor(renderPixel(), { 0, 0, 0, 255 }));
}
