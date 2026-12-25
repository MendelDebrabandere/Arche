#include "Tyche/Input/GameController.h"

#include <algorithm>
#include <SDL3/SDL.h>

using namespace tyche;

GameController::GameController(std::uint32_t id)
	: m_pController{ SDL_OpenGamepad(id) }
{
}

GameController::~GameController()
{
	SDL_CloseGamepad(m_pController);
}

void GameController::Update()
{
	m_PreviousButtons = m_Buttons;
	for (size_t i{}; i < m_ButtonCount; ++i)
	{
		const Button button{ static_cast<Button>(i) };
		m_Buttons[i] = IsButtonPushed(button) || IsStickPushed(button);
	}
}

bool GameController::IsButtonPushed(Button button) const
{
	auto position{ static_cast<SDL_GamepadButton>(button) };

	// Nintendo has A and B the other way around, and X and Y too. What the button says is what matters.
	if (SDL_GetGamepadButtonLabel(m_pController, SDL_GAMEPAD_BUTTON_SOUTH) == SDL_GAMEPAD_BUTTON_LABEL_B)
	{
		switch (button)
		{
		case Button::A:
			position = SDL_GAMEPAD_BUTTON_EAST;
			break;
		case Button::B:
			position = SDL_GAMEPAD_BUTTON_SOUTH;
			break;
		case Button::X:
			position = SDL_GAMEPAD_BUTTON_NORTH;
			break;
		case Button::Y:
			position = SDL_GAMEPAD_BUTTON_WEST;
			break;
		default:
			break;
		}
	}

	return SDL_GetGamepadButton(m_pController, position);
}

bool GameController::IsStickPushed(Button direction) const
{
	const int x{ SDL_GetGamepadAxis(m_pController, SDL_GAMEPAD_AXIS_LEFTX) };
	const int y{ SDL_GetGamepadAxis(m_pController, SDL_GAMEPAD_AXIS_LEFTY) };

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

void GameController::StartRumble(const Rumble& rumble)
{
	const auto toMotor = [](float strength) { return static_cast<Uint16>(std::clamp(strength, 0.f, 1.f) * 65535.f); };
	SDL_RumbleGamepad(m_pController, toMotor(rumble.Heavy), toMotor(rumble.Light), static_cast<Uint32>(rumble.Seconds * 1000.f));
}

bool GameController::IsPlayStation() const
{
	const SDL_GamepadType type{ SDL_GetGamepadType(m_pController) };
	return type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
}

std::uint32_t GameController::GetId() const
{
	return SDL_GetGamepadID(m_pController);
}
