#define SDL_MAIN_HANDLED
#include <crtdbg.h>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/ServiceLocator.h"
#include "Arche/Input/InputManager.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/SceneManager.h"
#include "Arche/Sound/SoundSystem.h"
#include "Test.h"

namespace
{
	struct TestCase
	{
		const char* Name{};
		void (*pFunction)(){};
	};

	// A function, because the tests register themselves before the globals of this file have to exist
	std::vector<TestCase>& GetTests()
	{
		static std::vector<TestCase> tests{};
		return tests;
	}

	int g_FailedChecks{};

	void Fail(const std::string& message, const std::source_location& location)
	{
		++g_FailedChecks;
		std::cout << location.file_name() << '(' << location.line() << "): " << message << '\n';
	}

	const std::filesystem::path& GetDataFolder()
	{
		static const std::filesystem::path folder{ std::filesystem::temp_directory_path() / ("ArcheTests" + std::to_string(SDL_GetPerformanceCounter())) };
		return folder;
	}

	// The engine without a visible window or speakers, so that the tests run anywhere
	class Engine final
	{
	public:
		Engine()
		{
			SDL_SetMainReady();
			SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
			SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
			SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1"); // The window never has the focus
			if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
				throw std::runtime_error(SDL_GetError());

			constexpr glm::ivec2 resolution{ 160, 90 };
			m_pWindow = SDL_CreateWindow("Tests", resolution.x, resolution.y, SDL_WINDOW_HIDDEN);
			arche::Renderer::GetInstance().Init(m_pWindow, resolution);

			std::filesystem::create_directories(GetDataFolder());
			arche::ResourceManager::GetInstance().Init(GetDataFolder().string() + '/');
		}

		~Engine()
		{
			arche::InputManager::GetInstance().Destroy();
			arche::ResourceManager::GetInstance().Destroy();
			arche::Renderer::GetInstance().Destroy();
			SDL_DestroyWindow(m_pWindow);
			SDL_Quit();

			std::error_code ignored{};
			std::filesystem::remove_all(GetDataFolder(), ignored);
		}

		Engine(const Engine&) = delete;
		Engine(Engine&&) = delete;
		Engine& operator=(const Engine&) = delete;
		Engine& operator=(Engine&&) = delete;

		// Every test starts with nothing in the engine
		static void Reset()
		{
			arche::SceneManager::GetInstance().RemoveAllScenes();
			arche::InputManager::GetInstance().RemoveAllInputs();
			arche::ServiceLocator::RegisterSoundSystem(nullptr);
			SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);

			arche::Renderer::GetInstance().SetCameraPosition({});
			arche::Renderer::GetInstance().Clear();
		}

	private:
		SDL_Window* m_pWindow{};
	};

	// Returns true when it passes
	bool Run(const TestCase& testCase)
	{
		const int failedBefore{ g_FailedChecks };
		try
		{
			testCase.pFunction();
		}
		catch (const std::exception& error)
		{
			++g_FailedChecks;
			std::cout << "Unexpected error: " << error.what() << '\n';
		}
		Engine::Reset();

		const bool hasPassed{ g_FailedChecks == failedBefore };
		std::cout << (hasPassed ? "ok      " : "FAILED  ") << testCase.Name << std::endl;
		return hasPassed;
	}
}

test::Registration::Registration(const char* name, void (*pFunction)())
{
	GetTests().push_back({ name, pFunction });
}

void test::Check(bool isTrue, const char* expression, const std::source_location& location)
{
	if (!isTrue)
		Fail(expression, location);
}

void test::CheckThrows(const std::function<void()>& function, const std::string& text, const std::source_location& location)
{
	try
	{
		function();
	}
	catch (const std::exception& error)
	{
		if (std::string{ error.what() }.find(text) == std::string::npos)
			Fail("Expected an error about \"" + text + "\", but got: " + error.what(), location);
		return;
	}
	Fail("Expected an error about \"" + text + '"', location);
}

bool test::IsNear(float left, float right, float tolerance)
{
	return std::abs(left - right) <= tolerance;
}

bool test::IsNear(const glm::vec2& left, const glm::vec2& right, float tolerance)
{
	return IsNear(left.x, right.x, tolerance) && IsNear(left.y, right.y, tolerance);
}

void test::WriteText(const std::string& file, const std::string& text)
{
	std::ofstream{ GetDataFolder() / file, std::ios::binary } << text;
}

void test::WriteImage(const std::string& file, const glm::ivec2& size, const std::function<arche::Color(int x, int y)>& getColor)
{
	SDL_Surface* pSurface{ SDL_CreateSurface(size.x, size.y, SDL_PIXELFORMAT_RGBA32) };
	for (int y{}; y < size.y; ++y)
	{
		for (int x{}; x < size.x; ++x)
		{
			const arche::Color color{ getColor(x, y) };
			SDL_WriteSurfacePixel(pSurface, x, y, color.r, color.g, color.b, color.a);
		}
	}
	IMG_SavePNG(pSurface, (GetDataFolder() / file).string().c_str());
	SDL_DestroySurface(pSurface);
}

arche::Color test::GetPixel(int x, int y)
{
	arche::Color color{};
	const SDL_Rect pixel{ x, y, 1, 1 };
	SDL_Surface* pSurface{ SDL_RenderReadPixels(arche::Renderer::GetInstance().GetSDLRenderer(), &pixel) };
	SDL_ReadSurfacePixel(pSurface, 0, 0, &color.r, &color.g, &color.b, &color.a);
	SDL_DestroySurface(pSurface);
	return color;
}

bool test::IsColor(const arche::Color& left, const arche::Color& right)
{
	return left.r == right.r && left.g == right.g && left.b == right.b;
}

// Runs every test, or only those with the given text in their name
int main(int argumentCount, char* arguments[])
{
	// A crash has to end the tests with an error, instead of waiting for someone to close a message
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	for ([[maybe_unused]] const int type : { _CRT_ASSERT, _CRT_ERROR })
	{
		_CrtSetReportMode(type, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
	}

	const std::string filter{ argumentCount > 1 ? arguments[1] : "" };

	try
	{
		const Engine engine{};
		int passed{};
		int failed{};
		for (const TestCase& testCase : GetTests())
		{
			if (std::string{ testCase.Name }.find(filter) == std::string::npos) continue;
			++(Run(testCase) ? passed : failed);
		}
		std::cout << '\n' << passed << " passed, " << failed << " failed\n";
		return failed > 0 || passed == 0 ? 1 : 0;
	}
	catch (const std::exception& error)
	{
		std::cout << "The tests could not start: " << error.what() << '\n';
		return 1;
	}
}
