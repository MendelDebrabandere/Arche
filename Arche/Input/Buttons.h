#pragma once

namespace arche
{
	// The numbers are those of SDL. InputManager.cpp checks that they match.
	enum class Key
	{
		Backspace = 8, Tab = 9, Enter = 13, Escape = 27, Space = 32,

		Number0 = '0', Number1, Number2, Number3, Number4, Number5, Number6, Number7, Number8, Number9,

		A = 'a', B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,

		F1 = 0x4000003A, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

		Right = 0x4000004F, Left, Down, Up,

		LeftControl = 0x400000E0, LeftShift, LeftAlt
	};

	// The buttons of a controller, with the names of an Xbox controller. On a PlayStation controller, A is the cross.
	// On a Nintendo controller they are the buttons with the same letters, which are in other places.
	enum class Button
	{
		A, B, X, Y,
		Back, Guide, Start,
		LeftStick, RightStick,
		LeftShoulder, RightShoulder,
		Up, Down, Left, Right
	};
}
