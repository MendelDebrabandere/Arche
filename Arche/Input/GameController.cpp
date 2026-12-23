#include "Arche/Input/GameController.h"

#include <SDL.h>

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
	for (size_t i{}; i < m_ButtonCount; ++i)
	{
		m_Buttons[i] = SDL_GameControllerGetButton(m_pController, static_cast<SDL_GameControllerButton>(i))
			|| IsStickPushed(static_cast<Button>(i));
	}
}

bool GameController::IsStickPushed(Button direction) const
{
	const int x{ SDL_GameControllerGetAxis(m_pController, SDL_CONTROLLER_AXIS_LEFTX) };
	const int y{ SDL_GameControllerGetAxis(m_pController, SDL_CONTROLLER_AXIS_LEFTY) };

	// Letting go takes more than pushing, so a stick that trembles in between doesn't count twice
	constexpr int pushDistance{ 16000 };
	constexpr int releaseDistance{ 11000 };
	const int distance{ m_PreviousButtons[static_cast<size_t>(direction)] ? releaseDistance : pushDistance };

	switch (direction)
	{
	case Button::Up:
		return y < -distance;
	case Button::Down:
		return y > distance;
	case Button::Left:
		return x < -distance;
	case Button::Right:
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

int GameController::GetId() const
{
	return SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(m_pController));
}
