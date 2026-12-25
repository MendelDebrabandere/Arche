#include "Controls.h"

#include <memory>

#include "Tyche/Core/Platform.h"
#include "Tyche/Input/InputManager.h"
#include "Tyche/Rendering/Renderer.h"
#include "CallCommand.h"

using namespace tyche;

namespace
{
	void Bind(std::initializer_list<Key> keys, InputManager::InputType type, const std::function<void()>& function)
	{
		for (const Key key : keys)
			InputManager::GetInstance().AddKeyboardCommand(key, type, std::make_unique<CallCommand>(function));
	}
}

void controls::Reset()
{
	InputManager::GetInstance().RemoveAllInputs();

	OnPress({ Key::F11 }, []
		{
			static bool isFullscreen{};
			isFullscreen = !isFullscreen;
			Renderer::GetInstance().SetFullscreen(isFullscreen);
		});
	OnPress({ Key::Escape }, [] { Quit(); });
}

void controls::OnHold(std::initializer_list<Key> keys, const std::function<void()>& function)
{
	Bind(keys, InputManager::InputType::Pressed, function);
}

void controls::OnPress(std::initializer_list<Key> keys, const std::function<void()>& function)
{
	Bind(keys, InputManager::InputType::OnDown, function);
}
