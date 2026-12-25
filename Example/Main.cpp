#include <exception>

#include "Arche/Arche.h"
#include "Arche/Core/Platform.h"
#include "ExampleGame.h"

namespace
{
	void Play()
	{
		// The data is copied next to the program, so it can start from any folder
		arche::Arche engine{ (arche::GetProgramFolder() / "Data/").string(), "Arche example: a garden without rain", ExampleGame::Resolution };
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
		arche::ShowError("The example has to stop", error.what());
		return 1;
	}
}
