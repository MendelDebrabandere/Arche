#include <memory>
#include <SDL.h>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/ServiceLocator.h"
#include "Arche/Core/Timer.h"
#include "Arche/Rendering/Texture2D.h"
#include "Arche/Sound/SoundSystem.h"
#include "Test.h"

using namespace arche;
using namespace test;

TEST("Time adds up the frames")
{
	auto& time{ Time::GetInstance() };
	const float start{ time.GetTotal() };
	time.Advance(0.01f);
	time.Advance(0.02f);
	CHECK(IsNear(time.GetDelta(), 0.02f, 0.0001f));
	CHECK(IsNear(time.GetTotal() - start, 0.03f, 0.0001f));
}

TEST("A very long frame doesn't make a very long step")
{
	auto& time{ Time::GetInstance() };
	const float start{ time.GetTotal() };
	time.Advance(3.f);
	CHECK(time.GetDelta() <= 0.05f);
	CHECK(IsNear(time.GetTotal() - start, 3.f));
}

TEST("No time goes by while the game is paused")
{
	auto& time{ Time::GetInstance() };
	time.Update();
	const float start{ time.GetTotal() };

	time.SetPaused(true);
	SDL_Delay(100);
	time.Update();
	CHECK(time.GetDelta() == 0.f);
	CHECK(time.GetRealDelta() > 0.f);

	// The pause doesn't count afterwards either
	time.SetPaused(false);
	time.Update();
	CHECK(time.GetTotal() - start < 0.08f);
}

TEST("A texture is loaded once, and let go when nobody uses it")
{
	WriteImage("shared.png", { 4, 2 }, [](int, int) { return SDL_Color{ 255, 0, 0, 255 }; });
	auto& resources{ ResourceManager::GetInstance() };

	std::shared_ptr<Texture2D> pFirst{ resources.LoadTexture("shared.png") };
	CHECK(pFirst == resources.LoadTexture("shared.png"));
	CHECK(pFirst->GetSize() == glm::vec2(4.f, 2.f));

	resources.ReleaseUnused();
	CHECK(pFirst == resources.LoadTexture("shared.png"));

	const std::weak_ptr<Texture2D> pWatched{ pFirst };
	pFirst.reset();
	CHECK(!pWatched.expired());
	resources.ReleaseUnused();
	CHECK(pWatched.expired());
}

TEST("A missing file is an error every time")
{
	auto& resources{ ResourceManager::GetInstance() };
	CHECK_THROWS(resources.LoadTexture("missing.png"), "missing.png");
	CHECK_THROWS(resources.LoadBitmapFont("missing.png"), "missing.png");
	CHECK_THROWS(resources.LoadBitmapFont("missing.png"), "missing.png");
	CHECK_THROWS(resources.LoadFont("missing.ttf", 12), "Failed to load font");
	CHECK_THROWS(resources.LoadFont("missing.ttf", 12), "Failed to load font");
}

namespace
{
	class CountingSoundSystem final : public SoundSystem
	{
	public:
		explicit CountingSoundSystem(int& soundCount) : m_SoundCount{ soundCount } {}

		void PlaySound(SoundGroup, const std::string&, int) override { ++m_SoundCount; }
		void PlayLoop(SoundGroup, const std::string&, int, float) override {}
		void StopLoop(SoundGroup, float) override {}
		void SetVolume(SoundGroup, int) override {}

	private:
		int& m_SoundCount;
	};
}

TEST("The service locator is silent until it gets a sound system")
{
	int soundCount{};
	ServiceLocator::GetSoundSystem().PlaySound(SoundGroup::Effects, "nothing.wav", 100);

	ServiceLocator::RegisterSoundSystem(std::make_unique<CountingSoundSystem>(soundCount));
	ServiceLocator::GetSoundSystem().PlaySound(SoundGroup::Effects, "counted.wav", 100);
	CHECK(soundCount == 1);

	ServiceLocator::RegisterSoundSystem(nullptr);
	ServiceLocator::GetSoundSystem().PlaySound(SoundGroup::Effects, "nothing.wav", 100);
	CHECK(soundCount == 1);
}
