#pragma once
#include <functional>
#include <initializer_list>

#include "Arche/Input/Buttons.h"

/**
 * The keys of the game. Each place starts with a clean slate and binds its own.
 */
namespace controls
{
	// Removes the keys of the last place, and binds the ones that always work
	void Reset();

	// Calls the function every frame while one of the keys is down
	void OnHold(std::initializer_list<arche::Key> keys, const std::function<void()>& function);
	// Calls the function once when one of the keys goes down
	void OnPress(std::initializer_list<arche::Key> keys, const std::function<void()>& function);
}
