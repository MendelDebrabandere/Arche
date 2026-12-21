#pragma once
#include "Command.h"

class ToggleSoundSysCommand final : public dae::Command
{
public:
	ToggleSoundSysCommand() = default;

	void Execute() override;
private:
	//Every scene makes a new command, so remember this between them
	inline static bool m_SoundIsOn{ true };
};
