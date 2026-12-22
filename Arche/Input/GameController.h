#pragma once
#include <bitset>
#include <SDL.h>

namespace arche
{
	// A controller of any brand. The left stick works as a directional pad too.
	// One that can't be opened stays silent.
	class GameController final
	{
	public:
		// The index is the one SDL gives to a device that was just connected
		explicit GameController(int deviceIndex);
		~GameController();
		GameController(const GameController& other) = delete;
		GameController(GameController&& other) = delete;
		GameController& operator=(const GameController& other) = delete;
		GameController& operator=(GameController&& other) = delete;

		void Update();

		// Since this frame
		bool IsDown(SDL_GameControllerButton button) const { return m_Buttons[button] && !m_PreviousButtons[button]; }
		bool IsUp(SDL_GameControllerButton button) const { return !m_Buttons[button] && m_PreviousButtons[button]; }
		// For as long as it is held
		bool IsPressed(SDL_GameControllerButton button) const { return m_Buttons[button]; }
		bool IsAnyPressed() const { return m_Buttons.any(); }

		// Its buttons have shapes instead of letters
		bool IsPlayStation() const;
		SDL_JoystickID GetId() const;

	private:
		bool IsStickPushed(SDL_GameControllerButton direction) const;

		SDL_GameController* m_pController{};
		std::bitset<SDL_CONTROLLER_BUTTON_MAX> m_Buttons{};
		std::bitset<SDL_CONTROLLER_BUTTON_MAX> m_PreviousButtons{};
	};
}
