#pragma once
#include <bitset>
#include <cstdint>

#include "Tyche/Input/Buttons.h"

struct SDL_Gamepad;

namespace tyche
{
	// How much a controller vibrates, from 0 to 1
	struct Rumble
	{
		float Heavy{}; // Low and slow, like something that falls
		float Light{}; // Small and quick, like a tick
		float Seconds{ 0.1f };
	};

	// A controller of any brand. The left stick works as a directional pad too.
	// One that can't be opened stays silent.
	class GameController final
	{
	public:
		// SDL gives every device that is connected another id
		explicit GameController(std::uint32_t id);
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

		// This replaces the rumble that is still going on. A controller without motors does nothing.
		void StartRumble(const Rumble& rumble);

		// Its buttons have shapes instead of letters
		bool IsPlayStation() const;
		std::uint32_t GetId() const;

	private:
		static constexpr size_t m_ButtonCount{ static_cast<size_t>(Button::Right) + 1 };

		bool IsButtonPushed(Button button) const;
		bool IsStickPushed(Button direction) const;

		SDL_Gamepad* m_pController{};
		std::bitset<m_ButtonCount> m_Buttons{};
		std::bitset<m_ButtonCount> m_PreviousButtons{};
	};
}
