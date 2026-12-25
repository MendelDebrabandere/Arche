#include <string>
#include <variant>
#include <vector>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Core/Timer.h"
#include "Tyche/Dialogue/DialogueBoxComponent.h"
#include "Tyche/Dialogue/DialogueComponent.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/Scene.h"
#include "Test.h"

using namespace tyche;
using namespace test;

namespace
{
	DialogueScript MakeScript(const std::string& text)
	{
		WriteText("dialogue.txt", text);
		return DialogueScript{ { ResourceManager::GetInstance().GetFullPath("dialogue.txt") } };
	}

	bool Holds(const DialogueMemory& memory, const std::string& condition)
	{
		return memory.Holds(DialogueMemory::ParseCondition(condition));
	}

	// Two people who talk, and a scene to do it in
	struct Conversation
	{
		explicit Conversation(const std::string& text)
		{
			pDialogue->AddSpeaker("A", {});
			pDialogue->AddSpeaker("B", {});
			pDialogue->AddCommand("remember", [this](const std::vector<std::string>& arguments)
				{
					pDialogue->GetMemory().Set(arguments.at(0));
					return DialogueComponent::Condition{};
				});
			pDialogue->AddCommand("wait", [this](const std::vector<std::string>&) { return [this] { return IsDoneWaiting; }; });
			pDialogue->SetScript(MakeScript(text));
		}

		// Plays one frame, and returns what is being said
		std::string Listen()
		{
			Time::GetInstance().Advance(0.01f);
			TestScene.Update();
			return pDialogue->GetLine() ? pDialogue->GetLine()->Text : "";
		}

		std::string GoOn()
		{
			pDialogue->Continue();
			return Listen();
		}

		Scene TestScene{ "test" };
		GameObject* pOwner{ TestScene.CreateGameObject() };
		DialogueComponent* pDialogue{ pOwner->AddComponent<DialogueComponent>() };
		bool IsDoneWaiting{};
	};
}

TEST("A condition compares what the memory knows")
{
	DialogueMemory memory{};
	memory.Set("trust", 3);
	memory.Set("met");

	CHECK(Holds(memory, ""));
	CHECK(Holds(memory, "met") && !Holds(memory, "never_met"));
	CHECK(!Holds(memory, "not met") && Holds(memory, "not never_met"));
	CHECK(Holds(memory, "trust = 3") && !Holds(memory, "trust = 2"));
	CHECK(Holds(memory, "trust < 4") && !Holds(memory, "trust < 3"));
	CHECK(Holds(memory, "trust > 2") && !Holds(memory, "trust > 3"));
	CHECK(Holds(memory, "trust <= 3") && Holds(memory, "trust >= 3"));
	CHECK(Holds(memory, "met and not never_met and trust >= 2"));
	CHECK(!Holds(memory, "met and trust > 5"));
}

TEST("A condition that isn't written well is an error")
{
	for (const std::string text : { "not", "trust >=", "trust >= many", "trust 3", "trust == 3", "not trust > 3", "met trust", "met and", "and met" })
		CHECK_THROWS(DialogueMemory::ParseCondition(text), text);
}

TEST("The memory survives saving and loading")
{
	const std::string path{ ResourceManager::GetInstance().GetFullPath("memory.txt") };
	DialogueMemory memory{};
	memory.Set("trust", -2);
	memory.Set("met the guard", 1);
	memory.Set("last", 5);
	memory.Save(path);

	DialogueMemory loaded{};
	loaded.Set("old");
	CHECK(loaded.Load(path));
	CHECK(loaded.Get("trust") == -2);
	CHECK(loaded.Get("met the guard") == 1);
	CHECK(loaded.Get("last") == 5);
	CHECK(!loaded.Has("old"));

	CHECK(!loaded.Load(path + ".missing"));
	CHECK_THROWS(loaded.Save("missing_folder/memory.txt"), "Failed to save");
}

TEST("The memory still loads a file that was written by hand")
{
	WriteText("by_hand.txt", "trust 4\r\nmet 1\r\n");
	DialogueMemory memory{};
	CHECK(memory.Load(ResourceManager::GetInstance().GetFullPath("by_hand.txt")));
	CHECK(memory.Get("trust") == 4 && memory.Get("met") == 1);
}

TEST("A script is read from its text")
{
	const DialogueScript script{ MakeScript(
		"// A note\r\n"
		"# start\r\n"
		"@give \"a red key\" 2 if trust >= 3\r\n"
		"GUARD (stern): Who: goes (there)?\r\n"
		"? [honest] A friend -> end\r\n"
		"? Nobody -> end if met\r\n"
		"-> end\r\n"
		"# end\r\n") };

	const DialogueSection& section{ script.GetSection("start") };
	CHECK(section.size() == 4);

	const auto& command{ std::get<DialogueCommand>(section[0]) };
	CHECK(command.Name == "give");
	CHECK((command.Arguments == std::vector<std::string>{ "a red key", "2" }));
	CHECK(command.Condition.size() == 1);

	const auto& line{ std::get<DialogueLine>(section[1]) };
	CHECK(line.Speaker == "GUARD" && line.Expression == "stern" && line.Text == "Who: goes (there)?");
	CHECK(line.Location.ends_with("line 4"));

	const auto& choices{ std::get<DialogueChoices>(section[2]) };
	CHECK(choices.size() == 2);
	CHECK(choices[0].Mark == "honest" && choices[0].Text == "A friend" && choices[0].Section == "end");
	CHECK(choices[1].Mark.empty() && choices[1].Text == "Nobody" && choices[1].Condition.size() == 1);

	CHECK(std::get<DialogueJump>(section[3]).Section == "end");
	CHECK(script.GetSection("end").empty());
}

TEST("A mistake in a script says where it is")
{
	CHECK_THROWS(MakeScript("A: Hello"), "line 1: The file has to start with a # section");
	CHECK_THROWS(MakeScript("# a\n\nhello"), "line 3: Expected a line");
	CHECK_THROWS(MakeScript("# a\n# a"), "line 2: There already is a section called a");
	CHECK_THROWS(MakeScript("# a\n? Yes -> a"), "line 2: A choice has to come right after a spoken line");
	CHECK_THROWS(MakeScript("# a\nA: Well?\n? Yes"), "line 3: A choice needs ->");
	CHECK_THROWS(MakeScript("# a\nA: Well?\n? Yes ->"), "line 3: A choice leads to a section");
	CHECK_THROWS(MakeScript("# a\nA: Well?\n? Yes -x a"), "line 3: A choice leads to a section");
	CHECK_THROWS(MakeScript("# a\n-> a if trust >"), "line 2: This is not a condition");
	CHECK_THROWS(MakeScript("# a\nA (happy: Hello"), "line 2");
	CHECK_THROWS(MakeScript("# a\n-> b"), "no section called \"b\"");
}

TEST("A script can only use speakers and commands that exist")
{
	CHECK_THROWS(Conversation("# a\nC: Hello"), "line 2: There is no speaker called C");
	CHECK_THROWS(Conversation("# a\n@dance"), "line 2: There is no command called @dance");
}

TEST("A conversation goes on line by line, and then ends")
{
	Conversation talk{ "# a\nA: One\n-> b\n# b\nB: Two" };
	talk.pDialogue->Start("a");
	CHECK(talk.Listen() == "One");
	CHECK(talk.Listen() == "One");
	CHECK(talk.GoOn() == "Two");
	CHECK(talk.GoOn().empty());
}

TEST("A conversation depends on what happened before")
{
	Conversation talk{ "# a\n-> again if met\nA: Hello\n@remember met\n# again\nA: Hello again" };
	talk.pDialogue->Start("a");
	CHECK(talk.Listen() == "Hello");
	talk.GoOn();
	talk.pDialogue->Start("a");
	CHECK(talk.Listen() == "Hello again");
}

TEST("The player can only pick choices that are offered")
{
	Conversation talk{ "# a\nA: Well?\n? Secret -> secret if knows\n? Yes -> yes\n# yes\nB: Good\n# secret\nB: Hush" };
	talk.pDialogue->Start("a");
	talk.Listen();
	CHECK(talk.pDialogue->GetChoices() && talk.pDialogue->GetChoices()->size() == 1);

	CHECK(talk.GoOn() == "Well?");
	talk.pDialogue->Choose(0);
	CHECK(talk.Listen() == "Good");
	CHECK(!talk.pDialogue->GetChoices());
}

TEST("A locked choice is shown, but the player can't pick it")
{
	Conversation talk{ "# a\nA: Well?\n? [ask] Ask for help -x\n? Yes -> yes\n? Secret -x if knows\n# yes\nB: Good" };
	talk.pDialogue->Start("a");
	talk.Listen();
	const DialogueChoices& choices{ *talk.pDialogue->GetChoices() };
	CHECK(choices.size() == 2);
	CHECK(choices[0].IsLocked() && choices[0].Mark == "ask" && choices[0].Text == "Ask for help");
	CHECK(!choices[1].IsLocked());

	talk.pDialogue->Choose(0);
	CHECK(talk.Listen() == "Well?");
	talk.pDialogue->Choose(1);
	CHECK(talk.Listen() == "Good");
}

TEST("A conversation waits for a command that takes time")
{
	Conversation talk{ "# a\n@wait\nA: Done" };
	talk.pDialogue->Start("a");
	CHECK(talk.Listen().empty());
	CHECK(talk.Listen().empty());
	CHECK(talk.pDialogue->IsPlaying());
	talk.IsDoneWaiting = true;
	CHECK(talk.Listen() == "Done");
	CHECK(talk.GoOn().empty());
	CHECK(!talk.pDialogue->IsPlaying());
}

TEST("An interrupted line starts again afterwards")
{
	Conversation talk{ "# a\nA: One\nA: Two\n# b\nB: Wait" };
	talk.pDialogue->Start("a");
	talk.Listen();
	CHECK(talk.GoOn() == "Two");
	talk.pDialogue->Interrupt("b");
	CHECK(talk.Listen() == "Wait");
	CHECK(talk.GoOn() == "Two");
	CHECK(talk.GoOn().empty());
}

TEST("A conversation can be interrupted before its first line")
{
	Conversation talk{ "# a\nA: One\n# b\nB: Wait" };
	talk.pDialogue->Start("a");
	talk.pDialogue->Interrupt("b");
	CHECK(talk.Listen() == "Wait");
	CHECK(talk.GoOn() == "One");
}

TEST("The jumps at the top of a section can be followed without playing it")
{
	Conversation talk{ "# a\n-> b if rain\n-> c if snow\nA: One\n-> b\n# b\n-> c\n# c\nA: Three" };
	CHECK(talk.pDialogue->FollowJumps("a") == "a");
	CHECK(talk.pDialogue->FollowJumps("b") == "c");
	talk.pDialogue->GetMemory().Set("rain");
	CHECK(talk.pDialogue->FollowJumps("a") == "c");
	CHECK(!talk.pDialogue->IsPlaying());
}

TEST("The history has what was said and picked, without tags")
{
	Conversation talk{ "# empty" };
	talk.pDialogue->AddTextStyle("loud", {});
	talk.pDialogue->SetScript(MakeScript("# a\nA: {loud Well}?\n? Yes -> yes\n# yes\nB: Good"));
	talk.pDialogue->Start("a");
	talk.Listen();
	talk.pDialogue->Choose(0, "A");
	talk.Listen();

	const auto& history{ talk.pDialogue->GetHistory() };
	CHECK(history.size() == 3);
	CHECK(history[0].Text == "Well?" && history[0].Speaker == "A" && !history[0].IsAnswer);
	CHECK(history[1].Text == "Yes" && history[1].IsAnswer);
	CHECK(history[2].Text == "Good" && history[2].Speaker == "B");
}

TEST("A line that starts again after an interruption is in the history once")
{
	Conversation talk{ "# a\nA: One" };
	talk.pDialogue->Start("a");
	talk.Listen();
	talk.pDialogue->Start("a");
	talk.Listen();
	CHECK(talk.pDialogue->GetHistory().size() == 1);
}

TEST("A stranger gets their name once the memory knows it")
{
	Conversation talk{ "# empty" };
	talk.pDialogue->AddSpeaker("C", { .Name = "Cleo" });
	talk.pDialogue->SetStranger("C", "knows_cleo", "A girl");
	talk.pDialogue->SetScript(MakeScript("# a\nC: Hi\n@remember knows_cleo\nC: I'm Cleo"));
	talk.pDialogue->Start("a");
	talk.Listen();
	CHECK(talk.pDialogue->GetName("C") == "A girl");
	talk.GoOn();
	CHECK(talk.pDialogue->GetName("C") == "Cleo");

	// What was said before keeps the name from that moment
	CHECK(talk.pDialogue->GetHistory()[0].Name == "A girl");
	CHECK(talk.pDialogue->GetHistory()[1].Name == "Cleo");
}

TEST("A conversation goes on in the new version of its script")
{
	Conversation talk{ "# a\nA: One\nA: Two\nA: Three" };
	talk.pDialogue->Start("a");
	talk.Listen();
	CHECK(talk.GoOn() == "Two");

	// A line that was changed is said again
	talk.pDialogue->ReplaceScript(MakeScript("# a\nA: One\nA: Too\nA: Three"));
	CHECK(talk.Listen() == "Too");

	// It is still the same line after something new came before it
	talk.pDialogue->ReplaceScript(MakeScript("# new\nB: Hi\n# a\nA: Zero\nA: One\nA: Too\nA: Three"));
	CHECK(talk.Listen() == "Too");
	CHECK(talk.GoOn() == "Three");

	// With a mistake, the old version stays
	CHECK_THROWS(talk.pDialogue->ReplaceScript(MakeScript("# a\nNOBODY: One")), "NOBODY");
	CHECK_THROWS(talk.pDialogue->ReplaceScript(MakeScript("# b\nA: One")), "a");
	CHECK(talk.Listen() == "Three");
}

TEST("A command that takes time doesn't start again in the new version of a script")
{
	Conversation talk{ "# a\n@wait\nA: Done" };
	talk.pDialogue->Start("a");
	CHECK(talk.Listen().empty());

	talk.pDialogue->ReplaceScript(MakeScript("# a\n@remember start\n@wait\nA: Finally"));
	CHECK(talk.Listen().empty());
	CHECK(!talk.pDialogue->GetMemory().Has("start"));

	talk.IsDoneWaiting = true;
	CHECK(talk.Listen() == "Finally");
}

TEST("Tags in the text change the letters inside them")
{
	const TextStyles styles{ { "loud", { .Motion = TextMotion::Shake } } };
	const auto letters{ ParseStyledText("I {loud am}{pause} ok", styles) };
	CHECK(letters.size() == 7);
	CHECK(letters.at(0).Style.Motion == TextMotion::None);
	CHECK(letters.at(2).Character == 'a' && letters.at(2).Style.Motion == TextMotion::Shake);
	CHECK(letters.at(4).Style.Motion == TextMotion::None && !letters.at(4).HasPause);
	CHECK(letters.at(5).Character == 'o' && letters.at(5).HasPause);
}

TEST("A mistake in a tag is found before the conversation starts")
{
	CHECK_THROWS(Conversation("# a\nA: {quiet Hello}"), "quiet");
	CHECK_THROWS(Conversation("# a\nA: Hello {pause"), "needs its own }");
	CHECK_THROWS(Conversation("# a\nA: Hello}"), "without a {");
}

TEST("A new script ends the conversation from the old one")
{
	Conversation talk{ "# a\nA: One\nA: Two" };
	talk.pDialogue->Start("a");
	talk.Listen();
	talk.pDialogue->SetScript(MakeScript("# a\nA: Three"));
	CHECK(!talk.pDialogue->GetLine());
	CHECK(talk.Listen().empty());
	talk.pDialogue->Start("a");
	CHECK(talk.Listen() == "Three");
}

namespace
{
	// Every letter is 3 pixels wide in a cell of 4 by 8
	DialogueBoxComponent* AddBox(const Conversation& talk)
	{
		WriteImage("letters.png", { 64, 48 }, [](int x, int) { return Color{ 255, 255, 255, static_cast<std::uint8_t>(x % 4 == 3 ? 0 : 255) }; });
		DialogueStyle style{};
		style.pFont = ResourceManager::GetInstance().LoadBitmapFont("letters.png");

		const auto pBox{ talk.pOwner->AddComponent<DialogueBoxComponent>() };
		pBox->SetStyle(style);
		return pBox;
	}

	void ListenFor(Conversation& talk, float seconds)
	{
		for (float time{}; time < seconds; time += 0.01f)
			talk.Listen();
	}
}

TEST("The dialogue box types the text, and then waits for the player")
{
	Conversation talk{ "# a\nA: Some words\nA: More" };
	const auto pBox{ AddBox(talk) };
	talk.pDialogue->Start("a");
	ListenFor(talk, 0.3f);
	CHECK(!pBox->IsWaiting());

	pBox->Confirm();
	CHECK(pBox->IsWaiting());
	pBox->Confirm();
	CHECK(talk.Listen() == "More");
	CHECK(!pBox->IsWaiting());
	ListenFor(talk, 1.f);
	CHECK(pBox->IsWaiting());
}

TEST("A question that comes back is typed again")
{
	Conversation talk{ "# a\nA: Again?\n? No -> b\n? Yes -> a\n# b" };
	const auto pBox{ AddBox(talk) };
	talk.pDialogue->Start("a");
	ListenFor(talk, 1.f);
	pBox->MoveSelection(1);
	pBox->Confirm();
	CHECK(talk.Listen() == "Again?");

	// The first confirm shows the rest of the text, and the second one picks the first choice
	pBox->Confirm();
	CHECK(talk.Listen() == "Again?");
	pBox->Confirm();
	CHECK(talk.Listen().empty());
}

TEST("The dialogue box skips the choices that are locked")
{
	Conversation talk{ "# a\nA: Well?\n? Zero -x\n? One -> one\n? Two -x\n? Three -> three\n# one\nB: 1\n# three\nB: 3" };
	const auto pBox{ AddBox(talk) };
	const auto pick = [&](int direction)
		{
			talk.pDialogue->Start("a");
			ListenFor(talk, 1.f);
			if (direction != 0) pBox->MoveSelection(direction);
			pBox->Confirm();
			return talk.Listen();
		};
	CHECK(pick(0) == "1");
	CHECK(pick(1) == "3");
	CHECK(pick(-1) == "3");
}

TEST("A dialogue box doesn't need icons in front of its choices")
{
	Conversation talk{ "# a\nA: Well?\n? [unknown] Yes -> a" };
	const auto pBox{ AddBox(talk) };
	talk.pDialogue->Start("a");
	ListenFor(talk, 1.f);
	CHECK(!pBox->IsWaiting());
	talk.TestScene.Render();
}

TEST("An automatic dialogue box goes on by itself")
{
	Conversation talk{ "# a\nA: One\nA: Two" };
	const auto pBox{ AddBox(talk) };
	pBox->SetAutomatic(true);
	talk.pDialogue->Start("a");
	CHECK(talk.Listen() == "One");
	ListenFor(talk, 2.f);
	CHECK(talk.Listen() == "Two");
	ListenFor(talk, 2.f);
	CHECK(talk.Listen().empty());
}

TEST("A portrait makes way for the next one on the same side, and shakes for a shock")
{
	constexpr Color red{ 255, 0, 0, 255 };
	constexpr Color blue{ 0, 0, 255, 255 };
	const auto createPortrait = [](const std::string& file, const Color& color)
		{
			WriteImage(file, { 90, 60 }, [&color](int, int) { return color; });
			const auto pPortrait{ std::make_shared<DialoguePortrait>() };
			pPortrait->pFaces = ResourceManager::GetInstance().LoadTexture(file);
			pPortrait->Expressions = { "calm", "shocked" };
			pPortrait->Motions = { { "shocked", PortraitMotion::Shake } };
			pPortrait->IsOnLeft = true;
			return pPortrait;
		};

	Conversation talk{ "# a\nA: Hello\nB: Hi\nB (shocked): Oh!" };
	talk.pDialogue->AddSpeaker("A", { .pPortrait = createPortrait("red.png", red) });
	talk.pDialogue->AddSpeaker("B", { .pPortrait = createPortrait("blue.png", blue) });
	const auto pBox{ AddBox(talk) };
	const int y{ Renderer::GetInstance().GetResolution().y - 4 };
	const auto renderPixel = [&talk, y](int x)
		{
			Renderer::GetInstance().Clear();
			talk.TestScene.Render();
			return GetPixel(x, y);
		};
	const auto goOn = [&talk, pBox]
		{
			pBox->Confirm();
			pBox->Confirm();
			talk.Listen();
		};

	talk.pDialogue->Start("a");
	ListenFor(talk, 1.f);
	CHECK(IsColor(renderPixel(4), red));

	// Red goes first, and then blue comes in
	goOn();
	ListenFor(talk, 0.05f);
	const Color leaving{ renderPixel(4) }; // A bit darker, because it isn't speaking
	CHECK(leaving.r > 100 && leaving.b == 0);
	ListenFor(talk, 1.f);
	CHECK(IsColor(renderPixel(4), blue));

	goOn();
	int moved{};
	for (int i{}; i < 40; ++i)
	{
		ListenFor(talk, 0.01f);
		moved += IsColor(renderPixel(0), blue) ? 0 : 1;
	}
	CHECK(moved > 0);
	ListenFor(talk, 0.5f);
	CHECK(IsColor(renderPixel(0), blue));
}
