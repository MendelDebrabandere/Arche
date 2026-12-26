#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <variant>

#include "Tyche/Core/ResourceManager.h"
#include "Editor/DialogueText.h"
#include "Editor/StoryEditor.h"
#include "Editor/StoryGraph.h"
#include "Editor/StyleTags.h"
#include "Editor/TextFile.h"
#include "Test.h"

using namespace tyche;

namespace
{
	constexpr const char* g_Talk{ "// A guard\r\n\r\n# gate\r\n  GUARD (stern): Who goes  there?\r\n? [honest] A friend -> friend if met_guard\r\n? Lost -x\r\n\r\n"
		"// Inside\r\n# friend\r\n@open gate\r\nGUARD: Come in.\r\n// Not yet\r\nGUARD: Mind the step.\r\n-> gate if late\r\n-> yard\r\n" };
	constexpr const char* g_Yard{ "# yard\nGUARD: Nice yard.\n@meet guard gate\n" };

	std::filesystem::path GetPath(const std::string& file)
	{
		return ResourceManager::GetInstance().GetFullPath(file);
	}

	StoryEditor CreateStory()
	{
		test::WriteText("talk.txt", g_Talk);
		test::WriteText("yard.txt", g_Yard);
		StorySettings settings{ .Parts = { { "First", { "talk.txt", "yard.txt" } } }, .LinkCommands = { "meet" } };
		settings.AddCast = [](DialogueComponent& dialogue)
			{
				dialogue.AddSpeaker("GUARD", { .Name = "Guard" });
				dialogue.AddTextStyle("shake", {});
			};
		return StoryEditor{ settings };
	}

	size_t FindLine(const StoryEditor& story, const std::string& text)
	{
		const auto& lines{ story.GetText().GetLines() };
		return static_cast<size_t>(std::ranges::find(lines, text, &DialogueText::Line::Text) - lines.begin());
	}

	std::string Toggle(std::string text, TextRange range, const std::string& style)
	{
		ToggleStyle(text, range, style);
		return text;
	}
}

TEST("Changing one line of a conversation leaves the rest of the file alone")
{
	StoryEditor story{ CreateStory() };
	CHECK(story.GetSection()->Name == "gate" && !story.HasUnsavedChanges());

	story.Select(FindLine(story, "GUARD: Come in."));
	story.Change("GUARD: Come in, quickly.");
	CHECK(story.HasUnsavedChanges());
	story.Save();

	std::string expected{ g_Talk };
	expected.replace(expected.find("Come in."), 8, "Come in, quickly.");
	CHECK(ReadTextFile(GetPath("talk.txt")) == expected && !story.HasUnsavedChanges());
	CHECK(ReadTextFile(GetPath("yard.txt")) == g_Yard);
}

TEST("Every change to a conversation can be undone, also in another file")
{
	StoryEditor story{ CreateStory() };
	story.Open("friend");
	story.Select(FindLine(story, "GUARD: Come in."));
	story.Change("GUARD: Come");
	story.Change("GUARD: Come here."); // Still the same step
	story.Split(5);
	CHECK(FindLine(story, "GUARD: Come") + 1 == FindLine(story, "GUARD: here."));
	CHECK(story.GetSelected() == FindLine(story, "GUARD: here."));
	story.Delete();
	CHECK(story.GetSelected() == FindLine(story, "GUARD: Come"));

	story.Open("yard");
	for (int i{}; i < 3; ++i)
		story.Undo();
	CHECK(!story.CanUndo() && !story.HasUnsavedChanges());
	CHECK(story.GetFile() == "talk.txt" && story.GetSection()->Name == "friend");
	story.Redo();
	CHECK(FindLine(story, "GUARD: Come here.") < story.GetText().GetLines().size());
}

TEST("A line with answers has to stay")
{
	StoryEditor story{ CreateStory() };
	story.Select(FindLine(story, "  GUARD (stern): Who goes  there?"));
	CHECK(!story.CanDelete());
	story.SelectNext(1);
	CHECK(story.GetSelected() == FindLine(story, "? [honest] A friend -> friend if met_guard"));
	CHECK(DialogueText::WriteChoice("? [honest] A friend -> friend if met_guard", "Me ") == "? [honest] Me -> friend if met_guard");
	CHECK(DialogueText::WriteChoice("? Lost -x", "Gone") == "? Gone -x");
}

TEST("What another program did to a conversation is never overwritten")
{
	StoryEditor story{ CreateStory() };
	story.Select(3);
	story.Change("GUARD: Halt!");
	test::WriteText("talk.txt", "# other\nGUARD: Hello.\n");
	story.Reload("talk.txt");
	CHECK(story.HasUnsavedChanges());
	CHECK_THROWS(story.Save(), "talk.txt was changed by another program");
	CHECK(ReadTextFile(GetPath("talk.txt")) == "# other\nGUARD: Hello.\n");

	test::WriteText("yard.txt", "# garden\nGUARD: Hello.\n");
	story.Reload("yard.txt");
	CHECK(story.FindFile("garden") == "yard.txt" && story.FindFile("yard").empty());
}

TEST("The editor knows where the story goes, and where it comes from")
{
	StoryEditor story{ CreateStory() };
	CHECK(story.GetOrigins("gate") == (std::vector<std::string>{ "friend", "yard" }));
	CHECK(story.FindFile("yard") == "yard.txt");

	const StoryGraph graph{ story, "talk.txt" };
	const auto& blocks{ graph.GetBlocks() };
	CHECK(blocks.size() == 2 && blocks[0].Exits.size() == 1 && blocks[1].Exits.size() == 2);
	CHECK(blocks[0].Exits[0].Target == 1 && blocks[1].Exits[0].Target == 0 && blocks[1].Exits[1].Target == -1);
	CHECK(blocks[1].Position.x > blocks[0].Position.x); // Although they go around in a circle
}

TEST("Playing starts at the step of the line")
{
	StoryEditor story{ CreateStory() };
	const auto getStep = [&story](const std::string& line)
		{
			story.PlayFrom(FindLine(story, line));
			return story.TakePlayRequest()->Step;
		};
	CHECK(getStep("  GUARD (stern): Who goes  there?") == 0);
	CHECK(getStep("? [honest] A friend -> friend if met_guard") == 0 && getStep("? Lost -x") == 0);
	story.Open("friend");
	CHECK(getStep("@open gate") == 0 && getStep("GUARD: Mind the step.") == 2 && getStep("-> yard") == 4);
	CHECK(!story.TakePlayRequest());
}

TEST("The editor says what is wrong with a line")
{
	StoryEditor story{ CreateStory() };
	const auto findMistake = [&story](const std::string& line)
		{
			story.Select(3);
			story.Change(line);
			return story.FindMistake(story.GetText().GetLines()[3]);
		};
	CHECK(findMistake("GUARD: Stop, {shake now}!").empty());
	CHECK(findMistake("GUARD: Stop, {wave now}!").find("wave") != std::string::npos);
	CHECK(findMistake("GUARD: Stop, {shake now!").find("needs its own }") != std::string::npos);
	CHECK(findMistake("NOBODY: Stop.").find("no speaker") != std::string::npos);
	CHECK(findMistake("GUARD (happy): Stop.").find("no face") != std::string::npos);
	CHECK(findMistake("GUARD: Caf\xC3\xA9.").find("font") != std::string::npos);
	CHECK(!findMistake("Stop").empty());
}

TEST("A style goes around the words that are selected")
{
	CHECK(Toggle("Come in now", { 5, 7 }, "shake") == "Come {shake in} now");
	CHECK(Toggle("Come in now", { 6, 6 }, "shake") == "Come {shake in} now"); // The word with the cursor
	CHECK(Toggle("Come in now", { 4, 8 }, "shake") == "Come {shake in} now");
	CHECK(Toggle("Come {shake in} now", { 13, 13 }, "shake") == "Come in now");
	CHECK(Toggle("Come {shake in} now", { 13, 13 }, "wave") == "Come {wave in} now");
	CHECK(Toggle("Come {shake in} now", { 0, 19 }, "wave") == "{wave Come in now}");
	CHECK(Toggle("Come {shake in} now", { 0, 13 }, "wave") == "{wave Come in} now");
	CHECK(Toggle("Come. {pause} Now", { 0, 17 }, "wave") == "{wave Come.} {pause} {wave Now}");

	std::string text{ "Come in now" };
	TextRange range{ 7, 7 };
	InsertPause(text, range);
	CHECK(text == "Come in {pause} now" && range.Start == 15);
}
