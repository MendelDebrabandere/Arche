#include <exception>
#include <memory>
#include <string>

#include "Tyche/Core/Platform.h"
#include "Editor/Editor.h"
#include "ExampleGame.h"

int main(int, char*[])
{
	try
	{
		tyche::Editor editor{ EXAMPLE_DATA, "Tyche editor: a garden without rain", ExampleGame::Resolution,
			[](const std::string& scene) { return std::make_unique<ExampleGame>(scene); }, ExampleGame::StartScene };
		editor.AddStory({
			.Parts = { { "The garden", { Garden::DialogueFile } } },
			.AddCast = Garden::AddCast,
			.CreateGame = [](const tyche::StoryPosition& start) { return std::make_unique<ExampleGame>(start.Section, start.Step); } });
		editor.Run();
		return 0;
	}
	catch (const std::exception& error)
	{
		tyche::ShowError("The editor has to stop", error.what());
		return 1;
	}
}
