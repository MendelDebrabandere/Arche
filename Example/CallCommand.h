#pragma once
#include <functional>
#include <utility>

#include "Arche/Input/Command.h"

/**
 * A command that calls a function
 */
class CallCommand final : public arche::Command
{
public:
	explicit CallCommand(std::function<void()> function) : m_Function{ std::move(function) } {}

	void Execute() override { m_Function(); }

private:
	std::function<void()> m_Function{};
};
