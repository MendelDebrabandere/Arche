#include <exception>
#include <memory>

#include "Arche/Arche.h"
#include "Arche/Core/Platform.h"
#include "Cellar.h"
#include "Garden.h"

namespace
{
	void Play()
	{
		// The data is copied next to the program, so it can start from any folder
		arche::Arche engine{ (arche::GetProgramFolder() / "Data/").string(), "Arche example: a garden without rain", { 480, 270 } };

		// Each place leads to the other one
		std::unique_ptr<Cellar> pCellar{};
		Garden garden{ [&pCellar] { pCellar->Enter(); } };
		pCellar = std::make_unique<Cellar>([&garden] { garden.Enter(); });

		garden.Enter();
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
