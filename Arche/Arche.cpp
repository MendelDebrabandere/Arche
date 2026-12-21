#include <stdexcept>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include "Arche.h"

#include <algorithm>
#include <chrono>
#include <thread>

#include "EventQueue.h"
#include "InputManager.h"
#include "SceneManager.h"
#include "Renderer.h"
#include "ResourceManager.h"
#include "ServiceLocator.h"
#include "SoundSystem.h"
#include "Timer.h"

using namespace arche;

SDL_Window* g_window{};

void PrintSDLVersion()
{
	SDL_version version;
	SDL_VERSION(&version)
	printf("We compiled against SDL version %u.%u.%u ...\n",
		version.major, version.minor, version.patch);

	SDL_GetVersion(&version);
	printf("We are linking against SDL version %u.%u.%u.\n",
		version.major, version.minor, version.patch);

	SDL_IMAGE_VERSION(&version)
	printf("We compiled against SDL_image version %u.%u.%u ...\n",
		version.major, version.minor, version.patch);

	version = *IMG_Linked_Version();
	printf("We are linking against SDL_image version %u.%u.%u.\n",
		version.major, version.minor, version.patch);

	SDL_TTF_VERSION(&version)
	printf("We compiled against SDL_ttf version %u.%u.%u ...\n",
		version.major, version.minor, version.patch);

	version = *TTF_Linked_Version();
	printf("We are linking against SDL_ttf version %u.%u.%u.\n",
		version.major, version.minor, version.patch);
}

// How many whole times the resolution fits on the screen, with room left for the title bar and task bar
int GetWindowScale(const glm::ivec2& resolution)
{
	constexpr int titleBarHeight{ 40 };

	SDL_Rect screen{};
	if (SDL_GetDisplayUsableBounds(0, &screen) != 0)
		return 1;

	return std::max(1, std::min(screen.w / resolution.x, (screen.h - titleBarHeight) / resolution.y));
}

Arche::Arche(const std::string& dataPath, const std::string& windowTitle, const glm::ivec2& resolution)
{
	PrintSDLVersion();

	// Without this, Windows stretches the window on screens with display scaling and blurs the pixels
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");

	if (SDL_Init(SDL_INIT_VIDEO) != 0) 
	{
		throw std::runtime_error(std::string("SDL_Init Error: ") + SDL_GetError());
	}

	const int windowScale{ GetWindowScale(resolution) };
	g_window = SDL_CreateWindow(
		windowTitle.c_str(),
		SDL_WINDOWPOS_CENTERED,
		SDL_WINDOWPOS_CENTERED,
		resolution.x * windowScale,
		resolution.y * windowScale,
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
	);
	if (g_window == nullptr) 
	{
		throw std::runtime_error(std::string("SDL_CreateWindow Error: ") + SDL_GetError());
	}

	Renderer::GetInstance().Init(g_window, resolution);

	ResourceManager::GetInstance().Init(dataPath);

	Time::GetInstance().Init();

	mpSceneManager = &SceneManager::GetInstance();
}

Arche::~Arche()
{
	// Everything that holds SDL resources has to let go of them before SDL shuts down
	InputManager::GetInstance().RemoveAllInputs();
	SceneManager::GetInstance().RemoveAllScenes();
	ResourceManager::GetInstance().Destroy();
	ServiceLocator::RegisterSoundSystem(nullptr);

	Renderer::GetInstance().Destroy();
	SDL_DestroyWindow(g_window);
	g_window = nullptr;
	SDL_Quit();
}

SceneManager* Arche::GetSceneManager() const
{
	return mpSceneManager;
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

		renderer.Render();

		ResourceManager::GetInstance().CheckForDeletedTextures();

		const float frameTime{ std::chrono::duration<float>(std::chrono::high_resolution_clock::now() - frameStart).count() };
		const float sleepTime{ maxFrameTime - frameTime };
		// CAP FPS IF NEEDED
		if (sleepTime > 0.f)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<LONGLONG>(sleepTime * 1000)));
		}
	}
}
