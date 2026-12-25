#include "Arche/Arche.h"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <thread>
#define SDL_MAIN_HANDLED // The game has a normal main function
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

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
	constexpr float g_FixedTimeStep{ 0.005f }; // 200 times per second

	// How many whole times the resolution fits on the screen, with room left for the title bar and task bar
	int GetWindowScale(const glm::ivec2& resolution)
	{
		constexpr int titleBarHeight{ 40 };

		SDL_Rect screen{};
		if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &screen))
			return 1;

		return std::max(1, std::min(screen.w / resolution.x, (screen.h - titleBarHeight) / resolution.y));
	}
}

Arche::Arche(const std::string& dataPath, const std::string& windowTitle, const glm::ivec2& resolution, Output output)
{
	SDL_SetMainReady();
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
	{
		throw std::runtime_error(std::string("SDL_Init Error: ") + SDL_GetError());
	}

	const int windowScale{ GetWindowScale(resolution) };
	m_pWindow = SDL_CreateWindow(windowTitle.c_str(), resolution.x * windowScale, resolution.y * windowScale, SDL_WINDOW_RESIZABLE);
	if (m_pWindow == nullptr) 
	{
		throw std::runtime_error(std::string("SDL_CreateWindow Error: ") + SDL_GetError());
	}

	Renderer::GetInstance().Init(output == Output::Window ? m_pWindow : nullptr, resolution);

	ResourceManager::GetInstance().Init(dataPath);

	Time::GetInstance().Init();
	Time::GetInstance().SetFixedTimeStep(g_FixedTimeStep);
}

Arche::~Arche()
{
	// Everything that holds SDL resources has to let go of them before SDL shuts down
	Reset();
	InputManager::GetInstance().Destroy();
	ResourceManager::GetInstance().Destroy();

	Renderer::GetInstance().Destroy();
	SDL_DestroyWindow(m_pWindow);
	SDL_Quit();
}

void Arche::Reset()
{
	InputManager::GetInstance().RemoveAllInputs();
	SceneManager::GetInstance().RemoveAllScenes();
	EventQueue::GetInstance().Clear();
	ServiceLocator::RegisterSoundSystem(nullptr);
	Time::GetInstance().SetPaused(false);
}

void Arche::Run()
{
	constexpr float minFrameTime{ 0.01f }; // At most 100 frames per second

	auto frameStart{ std::chrono::steady_clock::now() };
	while (BeginFrame())
	{
		Update();
		Render();

		const float frameTime{ std::chrono::duration<float>(std::chrono::steady_clock::now() - frameStart).count() };
		const float sleepTime{ minFrameTime - frameTime };
		if (sleepTime > 0.f)
			std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(sleepTime * 1000)));
		frameStart = std::chrono::steady_clock::now();
	}
}

bool Arche::BeginFrame()
{
	Time::GetInstance().Update();
	return InputManager::GetInstance().ProcessInput();
}

void Arche::Update()
{
	auto& sceneManager{ SceneManager::GetInstance() };

	m_Lag += Time::GetInstance().GetDelta();
	while (m_Lag >= g_FixedTimeStep)
	{
		sceneManager.FixedUpdate();
		sceneManager.UpdateCleanup();
		m_Lag -= g_FixedTimeStep;
	}

	sceneManager.Update();
	EventQueue::GetInstance().NotifyListeners();
	sceneManager.UpdateCleanup();
}

void Arche::Render() const
{
	const auto& renderer{ Renderer::GetInstance() };
	renderer.Clear();
	SceneManager::GetInstance().Render();
	renderer.Present();

	ResourceManager::GetInstance().ReleaseUnused();
}
