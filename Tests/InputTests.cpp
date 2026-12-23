#include <functional>
#include <memory>
#include <utility>
#include <SDL.h>

#include "Arche/Core/Platform.h"
#include "Arche/Input/InputManager.h"
#include "Test.h"

using namespace arche;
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

	void PushKey(Uint32 type, SDL_Keycode key, Uint8 repeat = 0)
	{
		SDL_Event event{};
		event.type = type;
		event.key.keysym.sym = key;
		event.key.repeat = repeat;
		SDL_PushEvent(&event);
	}
}

TEST("A key runs its command once when it goes down, and once when it comes up")
{
	auto& input{ InputManager::GetInstance() };
	int downCount{};
	int upCount{};
	input.AddKeyboardCommand(Key::A, InputManager::InputType::OnDown, std::make_unique<ScriptCommand>([&] { ++downCount; }));
	input.AddKeyboardCommand(Key::A, InputManager::InputType::OnRelease, std::make_unique<ScriptCommand>([&] { ++upCount; }));

	PushKey(SDL_KEYDOWN, SDLK_a);
	PushKey(SDL_KEYDOWN, SDLK_a, 1);
	PushKey(SDL_KEYDOWN, SDLK_b);
	CHECK(input.ProcessInput());
	CHECK(downCount == 1 && upCount == 0);

	PushKey(SDL_KEYUP, SDLK_a);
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

	PushKey(SDL_KEYDOWN, SDLK_a);
	PushKey(SDL_KEYDOWN, SDLK_a);
	input.ProcessInput();
	CHECK(count == 7);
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

	const int index{ SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0) };
	CHECK(index >= 0);
	SDL_Joystick* pJoystick{ SDL_JoystickOpen(index) };
	input.ProcessInput();

	SDL_JoystickSetVirtualButton(pJoystick, SDL_CONTROLLER_BUTTON_A, SDL_PRESSED);
	input.ProcessInput();
	input.ProcessInput();
	CHECK(downCount == 1 && holdCount == 2 && upCount == 0);
	CHECK(input.GetLastDevice() == InputDevice::Controller);

	SDL_JoystickSetVirtualButton(pJoystick, SDL_CONTROLLER_BUTTON_A, SDL_RELEASED);
	input.ProcessInput();
	CHECK(downCount == 1 && upCount == 1);

	SDL_JoystickClose(pJoystick);
	SDL_JoystickDetachVirtual(index);
	input.ProcessInput();
}

TEST("A controller rumbles, but only while the player uses it")
{
	static int rumbleCount{};
	static Uint16 heavy{};
	rumbleCount = 0;

	SDL_VirtualJoystickDesc description{};
	description.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
	description.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
	description.naxes = SDL_CONTROLLER_AXIS_MAX;
	description.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
	description.Rumble = [](void*, Uint16 newHeavy, Uint16)
		{
			heavy = newHeavy;
			++rumbleCount;
			return 0;
		};
	const int index{ SDL_JoystickAttachVirtualEx(&description) };
	CHECK(index >= 0);
	SDL_Joystick* pJoystick{ SDL_JoystickOpen(index) };

	auto& input{ InputManager::GetInstance() };
	PushKey(SDL_KEYDOWN, SDLK_a);
	input.ProcessInput();
	input.StartRumble({ .Heavy = 1.f });
	CHECK(rumbleCount == 0);

	SDL_JoystickSetVirtualButton(pJoystick, SDL_CONTROLLER_BUTTON_A, SDL_PRESSED);
	input.ProcessInput();
	input.StartRumble({ .Heavy = 1.f });
	CHECK(rumbleCount == 1 && heavy == 65535);

	input.SetCanRumble(false);
	input.StartRumble({ .Heavy = 0.5f });
	CHECK(rumbleCount == 1);
	input.SetCanRumble(true);

	SDL_JoystickClose(pJoystick);
	SDL_JoystickDetachVirtual(index);
	input.ProcessInput();
}
