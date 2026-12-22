#include "Arche/Input/InputManager.h"

using namespace arche;

bool InputManager::ProcessInput()
{
	m_RetiredCommands.clear();

	SDL_Event e;
	while (SDL_PollEvent(&e))
	{
		switch (e.type)
		{
		case SDL_QUIT:
			return false;
		case SDL_KEYDOWN:
		case SDL_KEYUP:
			HandleKey(e.key);
			break;
		//Also happens at the start for the controllers that are already there
		case SDL_CONTROLLERDEVICEADDED:
			m_ControllerPtrs.push_back(std::make_unique<GameController>(e.cdevice.which));
			break;
		case SDL_CONTROLLERDEVICEREMOVED:
			std::erase_if(m_ControllerPtrs, [&e](const auto& pController) { return pController->GetId() == e.cdevice.which; });
			break;
		default:
			break;
		}
	}

	//Gather the commands before executing them, because a command can change the input maps
	std::vector<Command*> commands{};

	//Keyboard Pressed continuously
	for (auto& mapPair : m_KeyboardActionMap)
	{
		if (mapPair.first.type == InputType::Pressed && IsKeyboardKeyDown(mapPair.first.key))
		{
			commands.push_back(mapPair.second.get());
		}
	}

	UpdateControllers(commands);

	m_InputsRemoved = false;
	for (Command* pCommand : commands)
	{
		pCommand->Execute();

		//The other commands belong to inputs that are gone now
		if (m_InputsRemoved)
			break;
	}

	return true;
}

void InputManager::HandleKey(const SDL_KeyboardEvent& event)
{
	//Repeats of a held down key don't count
	if (event.repeat != 0) return;

	m_LastDevice = InputDevice::Keyboard;

	const InputType type{ event.type == SDL_KEYDOWN ? InputType::OnDown : InputType::OnRelease };
	const auto it{ m_KeyboardActionMap.find({ static_cast<unsigned int>(event.keysym.sym), type }) };
	if (it != m_KeyboardActionMap.end())
	{
		it->second->Execute();
	}
}

void InputManager::UpdateControllers(std::vector<Command*>& commands)
{
	for (const auto& pController : m_ControllerPtrs)
	{
		pController->Update();
		if (pController->IsAnyPressed())
			m_LastDevice = pController->IsPlayStation() ? InputDevice::PlayStationController : InputDevice::Controller;

		for (const auto& [input, pCommand] : m_ControllerActionMap)
		{
			if ((input.type == InputType::OnDown && pController->IsDown(input.button)) ||
				(input.type == InputType::Pressed && pController->IsPressed(input.button)) ||
				(input.type == InputType::OnRelease && pController->IsUp(input.button)))
			{
				commands.push_back(pCommand.get());
			}
		}
	}
}

void InputManager::AddControllerCommand(SDL_GameControllerButton button, InputType type, std::unique_ptr<Command> pCommand)
{
	m_ControllerActionMap.insert({ InputDataController{ button, type }, std::move(pCommand) });
}

void InputManager::AddKeyboardCommand(unsigned int keyboardKey, InputType type, std::unique_ptr<Command> pCommand)
{
	m_KeyboardActionMap.insert({ InputDataKeyboard{ keyboardKey, type }, std::move(pCommand) });
}

bool InputManager::IsKeyboardKeyDown(unsigned int keyboardKey) const
{
	return SDL_GetKeyboardState(nullptr)[SDL_GetScancodeFromKey(static_cast<SDL_Keycode>(keyboardKey))] != 0;
}

void InputManager::RemoveAllInputs()
{
	//A command can call this while it is executing, so keep the commands alive until the next ProcessInput
	for (auto& mapPair : m_KeyboardActionMap)
		m_RetiredCommands.push_back(std::move(mapPair.second));
	for (auto& mapPair : m_ControllerActionMap)
		m_RetiredCommands.push_back(std::move(mapPair.second));

	m_KeyboardActionMap.clear();
	m_ControllerActionMap.clear();
	m_InputsRemoved = true;
}

void InputManager::Destroy()
{
	RemoveAllInputs();
	m_ControllerPtrs.clear();
}
