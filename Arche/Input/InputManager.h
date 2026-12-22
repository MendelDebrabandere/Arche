#pragma once
#include <compare>
#include <map>
#include <memory>
#include <vector>
#include <SDL.h>

#include "Arche/Core/Singleton.h"
#include "Arche/Input/Command.h"
#include "Arche/Input/GameController.h"

namespace arche
{
	enum class InputDevice
	{
		Keyboard,
		Controller,
		PlayStationController
	};

	class InputManager final : public Singleton<InputManager>
	{
	public:
		// Returns false once the player closes the window
		bool ProcessInput();

		enum class InputType
		{
			OnDown,
			Pressed,
			OnRelease
		};

		// These listen to every controller, also when it is connected later
		void AddControllerCommand(SDL_GameControllerButton button, InputType type, std::unique_ptr<Command> pCommand);
		void AddKeyboardCommand(unsigned int keyboardKey, InputType type, std::unique_ptr<Command> pCommand);

		bool IsKeyboardKeyDown(unsigned int keyboardKey) const;

		// The one the player used last, to name the right buttons on the screen
		InputDevice GetLastDevice() const { return m_LastDevice; }

		void RemoveAllInputs();
		// Lets go of the controllers, before SDL shuts down
		void Destroy();

	private:
		struct InputDataController
		{
			SDL_GameControllerButton button{};
			InputType type{};

			// The order in the map
			auto operator<=>(const InputDataController& other) const = default;
		};

		struct InputDataKeyboard
		{
			unsigned int key{};
			InputType type{};

			// The order in the map
			auto operator<=>(const InputDataKeyboard& other) const = default;
		};

		friend class Singleton<InputManager>;
		InputManager() = default;

		void HandleKey(const SDL_KeyboardEvent& event);
		void UpdateControllers(std::vector<Command*>& commands);

		std::map<InputDataController, std::unique_ptr<Command>> m_ControllerActionMap{};
		std::vector<std::unique_ptr<GameController>> m_ControllerPtrs{};

		std::map<InputDataKeyboard, std::unique_ptr<Command>> m_KeyboardActionMap{};

		InputDevice m_LastDevice{};
		std::vector<std::unique_ptr<Command>> m_RetiredCommands{};
		bool m_InputsRemoved{};
	};
}
