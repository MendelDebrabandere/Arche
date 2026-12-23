#include "Arche/Core/Platform.h"

#include <stdexcept>
#include <SDL.h>

namespace
{
	std::filesystem::path TakePath(char* pText)
	{
		if (!pText)
			throw std::runtime_error(std::string("Failed to find a folder: ") + SDL_GetError());

		// It can have the name of the player in it, which can have any letters
		const std::filesystem::path path{ reinterpret_cast<const char8_t*>(pText) };
		SDL_free(pText);
		return path;
	}
}

void arche::Quit()
{
	SDL_Event quit{};
	quit.type = SDL_QUIT;
	SDL_PushEvent(&quit);
}

void arche::ShowError(const std::string& title, const std::string& message)
{
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title.c_str(), message.c_str(), nullptr);
}

std::filesystem::path arche::GetProgramFolder()
{
	return TakePath(SDL_GetBasePath());
}

std::filesystem::path arche::GetSaveFolder(const std::string& company, const std::string& game)
{
	return TakePath(SDL_GetPrefPath(company.c_str(), game.c_str()));
}
