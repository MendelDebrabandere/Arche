#include <SDL.h>
#include "InputManager.h"

#include <algorithm>
#include "EventQueue.h"

using namespace arche;

bool InputManager::ProcessInput()
{
	m_RetiredCommands.clear();

	//Keyboard part
	SDL_Event e;
	while (SDL_PollEvent(&e))
	{
		if (e.type == SDL_QUIT)
		{
			return false;
		}

		//Only key events have a key, and repeats of a held down key don't count
		if ((e.type != SDL_KEYDOWN && e.type != SDL_KEYUP) || e.key.repeat != 0)
			continue;

		const SDL_Keycode key{ e.key.keysym.sym };

		//Keyboard OnDown and OnRelease
		const InputType type{ e.type == SDL_KEYDOWN ? InputType::OnDown : InputType::OnRelease };
		const auto it{ m_KeyboardActionMap.find(InputDataKeyboard{ static_cast<unsigned int>(key), type }) };
		if (it != m_KeyboardActionMap.end())
		{
			it->second->Execute();
		}

		//broadcast event of onkeydown
		if (e.type == SDL_KEYDOWN && ((key >= 'a' && key <= 'z') || key == SDLK_BACKSPACE))
		{
			EventQueue::GetInstance().SendEvent(Event{std::string{char(key)}});
		}
	}

	m_PressedKeys.clear();

	//Gather the commands before executing them, because a command can change the input maps
	std::vector<Command*> commands{};

	//Keyboard Pressed continuously
	const Uint8* state = SDL_GetKeyboardState(nullptr);
	for (auto& mapPair : m_KeyboardActionMap)
	{
		if (state[SDL_GetScancodeFromKey(static_cast<int>(mapPair.first.key))])
		{
			m_PressedKeys.push_back(mapPair.first.key);

			if (mapPair.first.type == InputType::Pressed)
			{
				commands.push_back(mapPair.second.get());
			}
		}
	}

	//Controller part
	for (auto& controller: m_ControllerPtrs)
	{
		controller->Update();

		for (auto& mapPair: m_ControllerActionMap)
		{
			if (mapPair.first.controllerID == controller->GetIdx())
			{
				if ((mapPair.first.type == InputType::OnDown && controller->IsDown(mapPair.first.button)) ||
					(mapPair.first.type == InputType::Pressed && controller->IsPressed(mapPair.first.button)) ||
					(mapPair.first.type == InputType::OnRelease && controller->IsUp(mapPair.first.button)))
				{
					commands.push_back(mapPair.second.get());
				}
			}
		}
	}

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

XBox360Controller* InputManager::GetController(unsigned int controllerIdx)
{
	for (auto& controller: m_ControllerPtrs)
	{
		if (controller->GetIdx() == controllerIdx)
		{
			return controller.get();
		}
	}
	return nullptr;
}


void InputManager::AddControllerCommand(XBox360Controller::ControllerButton button, unsigned int controllerID, InputType type, std::unique_ptr<Command> pCommand)
{
	//does controller exist yet?
	bool doesControllerExist{ false };
	for (const auto& controller : m_ControllerPtrs)
	{
		if (controller->GetIdx() == controllerID)
		{
			doesControllerExist = true;
			break;
		}
	}

	if (doesControllerExist == false)
	{
		//make new controller
		m_ControllerPtrs.push_back(std::make_unique<XBox360Controller>(controllerID));
	}

	//make the action and add it to the map
	InputDataController inputData{ controllerID, button, type };
	m_ControllerActionMap.insert(std::pair(inputData, std::move(pCommand)));
}

void InputManager::AddKeyboardCommand(unsigned int keyboardKey, InputType type, std::unique_ptr<Command> pCommand)
{
	//make the action and add it to the map
	InputDataKeyboard inputData{ keyboardKey, type };
	m_KeyboardActionMap.insert(std::pair(inputData, std::move(pCommand)));
}

bool InputManager::IsKeyboardKeyDown(unsigned int keyboardKey)
{
	return std::ranges::find(m_PressedKeys, keyboardKey) != m_PressedKeys.end();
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
