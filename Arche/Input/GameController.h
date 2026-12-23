#pragma once
#include <bitset>

#include "Arche/Input/Buttons.h"

struct _SDL_GameController;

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
		bool IsDown(Button button) const { return m_Buttons[static_cast<size_t>(button)] && !m_PreviousButtons[static_cast<size_t>(button)]; }
		bool IsUp(Button button) const { return !m_Buttons[static_cast<size_t>(button)] && m_PreviousButtons[static_cast<size_t>(button)]; }
		// For as long as it is held
		bool IsPressed(Button button) const { return m_Buttons[static_cast<size_t>(button)]; }
		bool IsAnyPressed() const { return m_Buttons.any(); }

		// Its buttons have shapes instead of letters
		bool IsPlayStation() const;
		int GetId() const;

	private:
		static constexpr size_t m_ButtonCount{ static_cast<size_t>(Button::Right) + 1 };

		bool IsStickPushed(Button direction) const;

		_SDL_GameController* m_pController{};
		std::bitset<m_ButtonCount> m_Buttons{};
		std::bitset<m_ButtonCount> m_PreviousButtons{};
	};
}
