#include <exception>
#include <memory>
#include <string>
#include <SDL.h>

#include "Arche/Arche.h"
#include "Cellar.h"
#include "Garden.h"

namespace
{
	void Play()
	{
		// The data is copied next to the program, so it can start from any folder
		const std::unique_ptr<char, decltype(&SDL_free)> pFolder{ SDL_GetBasePath(), SDL_free };
		arche::Arche engine{ std::string{ pFolder.get() } + "Data/", "Arche example: a garden without rain", { 480, 270 } };

		// Each place leads to the other one
		std::unique_ptr<Cellar> pCellar{};
		Garden garden{ [&pCellar] { pCellar->Enter(); } };
		pCellar = std::make_unique<Cellar>([&garden] { garden.Enter(); });

		garden.Enter();
		engine.Run();
	}
}

int main(int, char*[])
{
	try
	{
		Play();
		return 0;
	}
	catch (const std::exception& error)
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The example has to stop", error.what(), nullptr);
		return 1;
	}
}
