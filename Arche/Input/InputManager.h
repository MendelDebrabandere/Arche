#pragma once
#include <compare>
#include <map>
#include <memory>
#include <vector>

#include "Arche/Core/Singleton.h"
#include "Arche/Input/Command.h"
#include "Arche/Input/XBox360Controller.h"

namespace arche
{

	class InputManager final : public Singleton<InputManager>
	{
	public:
		bool ProcessInput();

		XBox360Controller* GetController(unsigned int controllerIdx);

		enum class InputType
		{
			OnDown,
			Pressed,
			OnRelease
		};

		void AddControllerCommand(XBox360Controller::ControllerButton button, unsigned int controllerID, InputType type, std::unique_ptr<Command> pCommand);
		void AddKeyboardCommand(unsigned int keyboardKey, InputType type, std::unique_ptr<Command> pCommand);

		bool IsKeyboardKeyDown(unsigned int keyboardKey) const;

		void RemoveAllInputs();

	private:
		struct InputDataController
		{
			unsigned int controllerID{};
			XBox360Controller::ControllerButton button{};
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

		std::map<InputDataController, std::unique_ptr<Command>> m_ControllerActionMap{};
		std::vector<std::unique_ptr<XBox360Controller>> m_ControllerPtrs{};

		std::map<InputDataKeyboard, std::unique_ptr<Command>> m_KeyboardActionMap{};

		std::vector<std::unique_ptr<Command>> m_RetiredCommands{};
		bool m_InputsRemoved{};
	};
}
