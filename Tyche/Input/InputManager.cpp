#include "Tyche/Input/InputManager.h"

#include <SDL3/SDL.h>

using namespace tyche;

static_assert(static_cast<int>(Key::Enter) == SDLK_RETURN && static_cast<int>(Key::Z) == SDLK_Z && static_cast<int>(Key::Number9) == SDLK_9);
static_assert(static_cast<int>(Key::F1) == SDLK_F1 && static_cast<int>(Key::F12) == SDLK_F12);
static_assert(static_cast<int>(Key::Right) == SDLK_RIGHT && static_cast<int>(Key::Up) == SDLK_UP && static_cast<int>(Key::LeftAlt) == SDLK_LALT);
static_assert(static_cast<int>(Button::Start) == SDL_GAMEPAD_BUTTON_START && static_cast<int>(Button::Right) == SDL_GAMEPAD_BUTTON_DPAD_RIGHT);

bool InputManager::ProcessInput()
{
	m_RetiredCommands.clear();

	SDL_Event e;
	while (SDL_PollEvent(&e))
	{
		if (m_OnEvent)
			m_OnEvent(e);

		switch (e.type)
		{
		case SDL_EVENT_QUIT:
			return false;
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
			// Repeats of a held down key don't count
			if (m_IsEnabled && !e.key.repeat)
				HandleKey(static_cast<Key>(e.key.key), e.type == SDL_EVENT_KEY_DOWN ? InputType::OnDown : InputType::OnRelease);
			break;
		//Also happens at the start for the controllers that are already there
		case SDL_EVENT_GAMEPAD_ADDED:
			m_ControllerPtrs.push_back(std::make_unique<GameController>(e.gdevice.which));
			break;
		case SDL_EVENT_GAMEPAD_REMOVED:
			std::erase_if(m_ControllerPtrs, [&e](const auto& pController) { return pController->GetId() == e.gdevice.which; });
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

	if (!m_IsEnabled)
		commands.clear();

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

void InputManager::HandleKey(Key key, InputType type)
{
	m_LastDevice = InputDevice::Keyboard;

	const auto it{ m_KeyboardActionMap.find({ key, type }) };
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

void InputManager::AddControllerCommand(Button button, InputType type, std::unique_ptr<Command> pCommand)
{
	m_ControllerActionMap.insert({ InputDataController{ button, type }, std::move(pCommand) });
}

void InputManager::AddKeyboardCommand(Key key, InputType type, std::unique_ptr<Command> pCommand)
{
	m_KeyboardActionMap.insert({ InputDataKeyboard{ key, type }, std::move(pCommand) });
}

bool InputManager::IsKeyboardKeyDown(Key key) const
{
	return m_IsEnabled && SDL_GetKeyboardState(nullptr)[SDL_GetScancodeFromKey(static_cast<SDL_Keycode>(key), nullptr)];
}

void InputManager::StartRumble(const Rumble& rumble)
{
	if (!m_CanRumble || m_LastDevice == InputDevice::Keyboard) return;

	for (const auto& pController : m_ControllerPtrs)
	{
		pController->StartRumble(rumble);
	}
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
