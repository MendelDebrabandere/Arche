#include <exception>
#include <memory>
#include <string>

#include "Arche/Core/Platform.h"
#include "Editor/Editor.h"
#include "ExampleGame.h"

int main(int, char*[])
{
	try
	{
		arche::Editor editor{ EXAMPLE_DATA, "Arche editor: a garden without rain", ExampleGame::Resolution,
			[](const std::string& scene) { return std::make_unique<ExampleGame>(scene); }, ExampleGame::StartScene };
		editor.Run();
		return 0;
	}
	catch (const std::exception& error)
	{
		arche::ShowError("The editor has to stop", error.what());
		return 1;
	}
}
