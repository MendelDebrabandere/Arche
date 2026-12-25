#include <exception>

#include "Tyche/Tyche.h"
#include "Tyche/Core/Platform.h"
#include "ExampleGame.h"

namespace
{
	void Play()
	{
		// The data is copied next to the program, so it can start from any folder
		tyche::Tyche engine{ (tyche::GetProgramFolder() / "Data/").string(), "Tyche example: a garden without rain", ExampleGame::Resolution };
		const ExampleGame game{};
		engine.Run();
	}
}

int main(int, char*[])
{
	try
	{
		Play();
		return 0;
	}
	catch (const std::exception& error)
	{
		tyche::ShowError("The example has to stop", error.what());
		return 1;
	}
}
