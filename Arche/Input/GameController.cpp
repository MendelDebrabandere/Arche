#include "Arche/Input/GameController.h"

using namespace arche;

GameController::GameController(int deviceIndex)
	: m_pController{ SDL_GameControllerOpen(deviceIndex) }
{
}

GameController::~GameController()
{
	SDL_GameControllerClose(m_pController);
}

void GameController::Update()
{
	m_PreviousButtons = m_Buttons;
	for (int i{}; i < SDL_CONTROLLER_BUTTON_MAX; ++i)
	{
		const auto button{ static_cast<SDL_GameControllerButton>(i) };
		m_Buttons[button] = SDL_GameControllerGetButton(m_pController, button) || IsStickPushed(button);
	}
}

bool GameController::IsStickPushed(SDL_GameControllerButton direction) const
{
	const int x{ SDL_GameControllerGetAxis(m_pController, SDL_CONTROLLER_AXIS_LEFTX) };
	const int y{ SDL_GameControllerGetAxis(m_pController, SDL_CONTROLLER_AXIS_LEFTY) };

	// Letting go takes more than pushing, so a stick that trembles in between doesn't count twice
	constexpr int pushDistance{ 16000 };
	constexpr int releaseDistance{ 11000 };
	const int distance{ m_PreviousButtons[direction] ? releaseDistance : pushDistance };

	switch (direction)
	{
	case SDL_CONTROLLER_BUTTON_DPAD_UP:
		return y < -distance;
	case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
		return y > distance;
	case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
		return x < -distance;
	case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
		return x > distance;
	default:
		return false;
	}
}

bool GameController::IsPlayStation() const
{
	const SDL_GameControllerType type{ SDL_GameControllerGetType(m_pController) };
	return type == SDL_CONTROLLER_TYPE_PS3 || type == SDL_CONTROLLER_TYPE_PS4 || type == SDL_CONTROLLER_TYPE_PS5;
}

SDL_JoystickID GameController::GetId() const
{
	return SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(m_pController));
}
