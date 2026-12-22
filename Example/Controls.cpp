#include "Controls.h"

#include <memory>
#include <SDL.h>

#include "Arche/Input/InputManager.h"
#include "Arche/Rendering/Renderer.h"
#include "CallCommand.h"

using namespace arche;

namespace
{
	void Bind(std::initializer_list<SDL_Keycode> keys, InputManager::InputType type, const std::function<void()>& function)
	{
		for (const SDL_Keycode key : keys)
			InputManager::GetInstance().AddKeyboardCommand(key, type, std::make_unique<CallCommand>(function));
	}
}

void controls::Reset()
{
	InputManager::GetInstance().RemoveAllInputs();

	OnPress({ SDLK_F11 }, []
		{
			static bool isFullscreen{};
			isFullscreen = !isFullscreen;
			Renderer::GetInstance().SetFullscreen(isFullscreen);
		});
	OnPress({ SDLK_ESCAPE }, []
		{
			SDL_Event quit{};
			quit.type = SDL_QUIT;
			SDL_PushEvent(&quit);
		});
}

void controls::OnHold(std::initializer_list<SDL_Keycode> keys, const std::function<void()>& function)
{
	Bind(keys, InputManager::InputType::Pressed, function);
}

void controls::OnPress(std::initializer_list<SDL_Keycode> keys, const std::function<void()>& function)
{
	Bind(keys, InputManager::InputType::OnDown, function);
}
