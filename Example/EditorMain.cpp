#include <exception>
#include <memory>

#include "Arche/Core/Platform.h"
#include "Editor/Editor.h"
#include "ExampleGame.h"

int main(int, char*[])
{
	try
	{
		arche::Editor editor{ (arche::GetProgramFolder() / "Data/").string(), "Arche editor: a garden without rain", ExampleGame::Resolution,
			[] { return std::make_unique<ExampleGame>(); } };
		editor.Run();
		return 0;
	}
	catch (const std::exception& error)
	{
		arche::ShowError("The editor has to stop", error.what());
		return 1;
	}
}
