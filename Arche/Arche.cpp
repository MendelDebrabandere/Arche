#include "Arche/Arche.h"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <thread>
#define SDL_MAIN_HANDLED // The game has a normal main function
#include <SDL.h>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/ServiceLocator.h"
#include "Arche/Core/Timer.h"
#include "Arche/Events/EventQueue.h"
#include "Arche/Input/InputManager.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/SceneManager.h"
#include "Arche/Sound/SoundSystem.h"

using namespace arche;

namespace
{
	// How many whole times the resolution fits on the screen, with room left for the title bar and task bar
	int GetWindowScale(const glm::ivec2& resolution)
	{
		constexpr int titleBarHeight{ 40 };

		SDL_Rect screen{};
		if (SDL_GetDisplayUsableBounds(0, &screen) != 0)
			return 1;

		return std::max(1, std::min(screen.w / resolution.x, (screen.h - titleBarHeight) / resolution.y));
	}
}

Arche::Arche(const std::string& dataPath, const std::string& windowTitle, const glm::ivec2& resolution)
{
	// Without this, Windows stretches the window on screens with display scaling and blurs the pixels
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");

	SDL_SetMainReady();
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) 
	{
		throw std::runtime_error(std::string("SDL_Init Error: ") + SDL_GetError());
	}

	const int windowScale{ GetWindowScale(resolution) };
	m_pWindow = SDL_CreateWindow(
		windowTitle.c_str(),
		SDL_WINDOWPOS_CENTERED,
		SDL_WINDOWPOS_CENTERED,
		resolution.x * windowScale,
		resolution.y * windowScale,
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
	);
	if (m_pWindow == nullptr) 
	{
		throw std::runtime_error(std::string("SDL_CreateWindow Error: ") + SDL_GetError());
	}

	Renderer::GetInstance().Init(m_pWindow, resolution);

	ResourceManager::GetInstance().Init(dataPath);

	Time::GetInstance().Init();
}

Arche::~Arche()
{
	// Everything that holds SDL resources has to let go of them before SDL shuts down
	InputManager::GetInstance().Destroy();
	SceneManager::GetInstance().RemoveAllScenes();
	ResourceManager::GetInstance().Destroy();
	ServiceLocator::RegisterSoundSystem(nullptr);

	Renderer::GetInstance().Destroy();
	SDL_DestroyWindow(m_pWindow);
	SDL_Quit();
}

void Arche::Run()
{
	auto& renderer = Renderer::GetInstance();
	auto& sceneManager = SceneManager::GetInstance();
	auto& input = InputManager::GetInstance();
	auto& time = Time::GetInstance();
	auto& events = EventQueue::GetInstance();

	bool doContinue = true;
	constexpr float fixedTimeStep{ 0.005f }; // 200 times per second
	constexpr float maxFrameTime{ 0.01f }; // cap fps at 100
	float lag{};
	time.SetFixedTimeStep(fixedTimeStep);

	while (doContinue)
	{
		const auto frameStart{ std::chrono::high_resolution_clock::now() };

		time.Update();
		lag += time.GetDelta();

		doContinue = input.ProcessInput();

		while (lag >= fixedTimeStep)
		{
			sceneManager.FixedUpdate();
			sceneManager.UpdateCleanup();
			lag -= fixedTimeStep;
		}

		sceneManager.Update();

		events.NotifyListeners();

		sceneManager.UpdateCleanup();

		renderer.Clear();
		sceneManager.Render();
		renderer.Present();

		ResourceManager::GetInstance().ReleaseUnused();

		const float frameTime{ std::chrono::duration<float>(std::chrono::high_resolution_clock::now() - frameStart).count() };
		const float sleepTime{ maxFrameTime - frameTime };
		// CAP FPS IF NEEDED
		if (sleepTime > 0.f)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(sleepTime * 1000)));
		}
	}
}
