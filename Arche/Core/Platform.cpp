#include "Arche/Core/Platform.h"

#include <memory>
#include <stdexcept>
#include <SDL3/SDL.h>

namespace
{
	std::filesystem::path ToPath(const char* pText)
	{
		if (!pText)
			throw std::runtime_error(std::string("Failed to find a folder: ") + SDL_GetError());

		// It can have the name of the player in it, which can have any letters
		return reinterpret_cast<const char8_t*>(pText);
	}
}

void arche::Quit()
{
	SDL_Event quit{};
	quit.type = SDL_EVENT_QUIT;
	SDL_PushEvent(&quit);
}

void arche::ShowError(const std::string& title, const std::string& message)
{
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title.c_str(), message.c_str(), nullptr);
}

std::filesystem::path arche::GetProgramFolder()
{
	return ToPath(SDL_GetBasePath());
}

std::filesystem::path arche::GetSaveFolder(const std::string& company, const std::string& game)
{
	const std::unique_ptr<char, decltype(&SDL_free)> pPath{ SDL_GetPrefPath(company.c_str(), game.c_str()), SDL_free };
	return ToPath(pPath.get());
}
