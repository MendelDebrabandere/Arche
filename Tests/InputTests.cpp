#include <functional>
#include <memory>
#include <utility>
#include <SDL3/SDL.h>

#include "Tyche/Core/Platform.h"
#include "Tyche/Input/InputManager.h"
#include "Test.h"

using namespace tyche;
using namespace test;

namespace
{
	class ScriptCommand final : public Command
	{
	public:
		explicit ScriptCommand(std::function<void()> function) : m_Function{ std::move(function) } {}

		void Execute() override { m_Function(); }

	private:
		std::function<void()> m_Function{};
	};

	void PushKey(SDL_EventType type, SDL_Keycode key, bool isRepeat = false)
	{
		SDL_Event event{};
		event.type = type;
		event.key.key = key;
		event.key.repeat = isRepeat;
		SDL_PushEvent(&event);
	}

	SDL_VirtualJoystickDesc DescribeController()
	{
		SDL_VirtualJoystickDesc description{};
		SDL_INIT_INTERFACE(&description);
		description.type = SDL_JOYSTICK_TYPE_GAMEPAD;
		description.naxes = SDL_GAMEPAD_AXIS_COUNT;
		description.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
		return description;
	}

	// Connected for as long as it exists
	class VirtualController final
	{
	public:
		explicit VirtualController(const SDL_VirtualJoystickDesc& description = DescribeController())
			: m_Id{ SDL_AttachVirtualJoystick(&description) }
			, m_pJoystick{ SDL_OpenJoystick(m_Id) }
		{
			CHECK(m_pJoystick);
		}

		~VirtualController()
		{
			SDL_CloseJoystick(m_pJoystick);
			SDL_DetachVirtualJoystick(m_Id);
			InputManager::GetInstance().ProcessInput();
		}

		VirtualController(const VirtualController&) = delete;
		VirtualController(VirtualController&&) = delete;
		VirtualController& operator=(const VirtualController&) = delete;
		VirtualController& operator=(VirtualController&&) = delete;

		void SetButton(SDL_GamepadButton button, bool isDown) const { SDL_SetJoystickVirtualButton(m_pJoystick, button, isDown); }

	private:
		SDL_JoystickID m_Id{};
		SDL_Joystick* m_pJoystick{};
	};
}

TEST("A key runs its command once when it goes down, and once when it comes up")
{
	auto& input{ InputManager::GetInstance() };
	int downCount{};
	int upCount{};
	input.AddKeyboardCommand(Key::A, InputManager::InputType::OnDown, std::make_unique<ScriptCommand>([&] { ++downCount; }));
	input.AddKeyboardCommand(Key::A, InputManager::InputType::OnRelease, std::make_unique<ScriptCommand>([&] { ++upCount; }));

	PushKey(SDL_EVENT_KEY_DOWN, SDLK_A);
	PushKey(SDL_EVENT_KEY_DOWN, SDLK_A, true);
	PushKey(SDL_EVENT_KEY_DOWN, SDLK_B);
	CHECK(input.ProcessInput());
	CHECK(downCount == 1 && upCount == 0);

	PushKey(SDL_EVENT_KEY_UP, SDLK_A);
	CHECK(input.ProcessInput());
	CHECK(downCount == 1 && upCount == 1);
}

TEST("A command can remove all inputs, and then still finish")
{
	auto& input{ InputManager::GetInstance() };
	int count{};
	const auto pAlive{ std::make_shared<int>(7) };
	input.AddKeyboardCommand(Key::A, InputManager::InputType::OnDown, std::make_unique<ScriptCommand>([&count, pAlive]
		{
			InputManager::GetInstance().RemoveAllInputs();
			count += *pAlive;
		}));

	PushKey(SDL_EVENT_KEY_DOWN, SDLK_A);
	PushKey(SDL_EVENT_KEY_DOWN, SDLK_A);
	input.ProcessInput();
	CHECK(count == 7);
}

TEST("Input that isn't enabled reaches nobody but the event listener")
{
	auto& input{ InputManager::GetInstance() };
	int commandCount{};
	int eventCount{};
	input.AddKeyboardCommand(Key::A, InputManager::InputType::OnDown, std::make_unique<ScriptCommand>([&] { ++commandCount; }));
	input.SetEventListener([&](const SDL_Event& event) { eventCount += event.type == SDL_EVENT_KEY_DOWN; });

	input.SetEnabled(false);
	PushKey(SDL_EVENT_KEY_DOWN, SDLK_A);
	input.ProcessInput();
	CHECK(commandCount == 0 && eventCount == 1);

	input.SetEnabled(true);
	PushKey(SDL_EVENT_KEY_DOWN, SDLK_A);
	input.ProcessInput();
	CHECK(commandCount == 1 && eventCount == 2);

	input.SetEventListener({});
}

TEST("Closing the window ends the game")
{
	Quit();
	CHECK(!InputManager::GetInstance().ProcessInput());
}

TEST("A controller that is connected later runs its commands")
{
	auto& input{ InputManager::GetInstance() };
	int downCount{};
	int holdCount{};
	int upCount{};
	input.AddControllerCommand(Button::A, InputManager::InputType::OnDown, std::make_unique<ScriptCommand>([&] { ++downCount; }));
	input.AddControllerCommand(Button::A, InputManager::InputType::Pressed, std::make_unique<ScriptCommand>([&] { ++holdCount; }));
	input.AddControllerCommand(Button::A, InputManager::InputType::OnRelease, std::make_unique<ScriptCommand>([&] { ++upCount; }));

	const VirtualController controller{};
	input.ProcessInput();

	controller.SetButton(SDL_GAMEPAD_BUTTON_SOUTH, true);
	input.ProcessInput();
	input.ProcessInput();
	CHECK(downCount == 1 && holdCount == 2 && upCount == 0);
	CHECK(input.GetLastDevice() == InputDevice::Controller);

	controller.SetButton(SDL_GAMEPAD_BUTTON_SOUTH, false);
	input.ProcessInput();
	CHECK(downCount == 1 && upCount == 1);
}

TEST("A button is the one with that name on it, also when it is in another place")
{
	auto& input{ InputManager::GetInstance() };
	int count{};
	input.AddControllerCommand(Button::A, InputManager::InputType::OnDown, std::make_unique<ScriptCommand>([&] { ++count; }));

	SDL_VirtualJoystickDesc description{ DescribeController() };
	description.vendor_id = 0x057e; // Nintendo
	description.product_id = 0x2009; // The Pro Controller of the Switch
	const VirtualController controller{ description };
	input.ProcessInput();

	controller.SetButton(SDL_GAMEPAD_BUTTON_SOUTH, true);
	input.ProcessInput();
	CHECK(count == 0);

	controller.SetButton(SDL_GAMEPAD_BUTTON_EAST, true);
	input.ProcessInput();
	CHECK(count == 1);
}

TEST("A controller rumbles, but only while the player uses it")
{
	static int rumbleCount{};
	static Uint16 heavy{};
	rumbleCount = 0;

	SDL_VirtualJoystickDesc description{ DescribeController() };
	description.Rumble = [](void*, Uint16 newHeavy, Uint16)
		{
			heavy = newHeavy;
			++rumbleCount;
			return true;
		};
	const VirtualController controller{ description };

	auto& input{ InputManager::GetInstance() };
	PushKey(SDL_EVENT_KEY_DOWN, SDLK_A);
	input.ProcessInput();
	input.StartRumble({ .Heavy = 1.f });
	CHECK(rumbleCount == 0);

	controller.SetButton(SDL_GAMEPAD_BUTTON_SOUTH, true);
	input.ProcessInput();
	input.StartRumble({ .Heavy = 1.f });
	CHECK(rumbleCount == 1 && heavy == 65535);

	input.SetCanRumble(false);
	input.StartRumble({ .Heavy = 0.5f });
	CHECK(rumbleCount == 1);
	input.SetCanRumble(true);
}
