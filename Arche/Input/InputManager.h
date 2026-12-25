#pragma once
#include <compare>
#include <functional>
#include <map>
#include <memory>
#include <vector>

#include "Arche/Core/Singleton.h"
#include "Arche/Input/Buttons.h"
#include "Arche/Input/Command.h"
#include "Arche/Input/GameController.h"

union SDL_Event;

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
		void AddControllerCommand(Button button, InputType type, std::unique_ptr<Command> pCommand);
		void AddKeyboardCommand(Key key, InputType type, std::unique_ptr<Command> pCommand);

		bool IsKeyboardKeyDown(Key key) const;

		// The one the player used last, to name the right buttons on the screen
		InputDevice GetLastDevice() const { return m_LastDevice; }

		// Only while the player uses a controller
		void StartRumble(const Rumble& rumble);
		// For players who don't like it
		void SetCanRumble(bool canRumble) { m_CanRumble = canRumble; }

		// While it isn't enabled, the game doesn't notice any key or button
		void SetEnabled(bool isEnabled) { m_IsEnabled = isEnabled; }
		// Hears everything that SDL reports, also what is no input for the game. Meant for tools such as the editor.
		void SetEventListener(const std::function<void(const SDL_Event&)>& onEvent) { m_OnEvent = onEvent; }

		void RemoveAllInputs();
		// Lets go of the controllers, before SDL shuts down
		void Destroy();

	private:
		struct InputDataController
		{
			Button button{};
			InputType type{};

			// The order in the map
			auto operator<=>(const InputDataController& other) const = default;
		};

		struct InputDataKeyboard
		{
			Key key{};
			InputType type{};

			// The order in the map
			auto operator<=>(const InputDataKeyboard& other) const = default;
		};

		friend class Singleton<InputManager>;
		InputManager() = default;

		void HandleKey(Key key, InputType type);
		void UpdateControllers(std::vector<Command*>& commands);

		std::map<InputDataController, std::unique_ptr<Command>> m_ControllerActionMap{};
		std::vector<std::unique_ptr<GameController>> m_ControllerPtrs{};

		std::map<InputDataKeyboard, std::unique_ptr<Command>> m_KeyboardActionMap{};

		InputDevice m_LastDevice{};
		bool m_CanRumble{ true };
		bool m_IsEnabled{ true };
		std::function<void(const SDL_Event&)> m_OnEvent{};
		std::vector<std::unique_ptr<Command>> m_RetiredCommands{};
		bool m_InputsRemoved{};
	};
}
