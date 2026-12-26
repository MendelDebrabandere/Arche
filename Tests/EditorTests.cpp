#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Core/Timer.h"
#include "Tyche/Effects/ShadowComponent.h"
#include "Tyche/Events/EventQueue.h"
#include "Tyche/Rendering/SpriteComponent.h"
#include "Tyche/Scene/PropertyList.h"
#include "Tyche/Scene/Scene.h"
#include "Tyche/Scene/SceneFile.h"
#include "Tyche/Scene/SceneManager.h"
#include "Editor/Picking.h"
#include "Editor/PlayMode.h"
#include "Editor/SceneEditor.h"
#include "Editor/TextDocument.h"
#include "Editor/Zoom.h"
#include "Test.h"

using namespace tyche;
using namespace test;

namespace
{
	class TestGame final : public Game
	{
	public:
		explicit TestGame(const std::string& scene)
		{
			if (scene != "place")
				throw std::runtime_error("no such scene");

			++s_Count;
			Scene* pScene{ SceneManager::GetInstance().CreateScene("place") };
			pScene->CreateGameObject()->SetName("robot");
			SceneManager::GetInstance().SetActiveScene(pScene);
		}
		~TestGame() override { --s_Count; }

		static inline int s_Count{};
	};

	std::string GetPath(const std::string& file)
	{
		return ResourceManager::GetInstance().GetFullPath(file);
	}

	std::string ReadText(const std::string& file)
	{
		std::ifstream stream{ GetPath(file), std::ios::binary };
		std::ostringstream text{};
		text << stream.rdbuf();
		return text.str();
	}

	void WriteScene(const std::string& text)
	{
		std::ofstream{ GetPath("edit.scene"), std::ios::binary } << text;
	}

	std::string GetPosition(const GameObject& object)
	{
		return ToText(object.GetTransform()->GetLocalPosition());
	}

	const std::string g_SceneText{
		"// The garden\r\n"
		"object tree\r\n"
		"\t// Not too far to the right\r\n"
		"\tposition 10 20\r\n"
		"\tcomponent Shadow\r\n"
		"\t\twidth 26\r\n"
		"\tobject nest\r\n"
		"\t\tposition 1 2\r\n"
		"\r\n"
		"// Another one\r\n"
		"object tree\r\n"
		"\tcomponent Shadow\r\n" };

	std::unique_ptr<Game> CreateGame(const std::string& scene)
	{
		return std::make_unique<TestGame>(scene);
	}

	GameObject* GetRobot()
	{
		return SceneManager::GetInstance().GetActiveScene()->Find("robot");
	}

	float GetTimeOfOneFrame()
	{
		Time::GetInstance().Advance(0.01f);
		return Time::GetInstance().GetDelta();
	}

	class EventCounter final : public EventListener
	{
	public:
		EventCounter() { EventQueue::GetInstance().AddListener(this); }
		~EventCounter() override { EventQueue::GetInstance().RemoveListener(this); }

		void OnEvent(const Event&) override { ++Count; }

		int Count{};
	};
}

TEST("Time only goes by between Play and Stop")
{
	PlayMode playMode{ CreateGame };
	CHECK(!playMode.IsPlaying() && GetTimeOfOneFrame() == 0.f);

	playMode.Play("place");
	CHECK(playMode.IsPlaying() && GetTimeOfOneFrame() > 0.f);

	playMode.Stop();
	CHECK(!playMode.IsPlaying() && GetTimeOfOneFrame() == 0.f);
}

TEST("There is only a game between Play and Stop, and it is new each time")
{
	PlayMode playMode{ CreateGame };
	CHECK(TestGame::s_Count == 0);

	playMode.Play("place");
	GetRobot()->GetTransform()->SetLocalPosition({ 50.f, 0.f });
	EventQueue::GetInstance().SendEvent({ "still waiting" });
	playMode.Stop();
	CHECK(TestGame::s_Count == 0 && !SceneManager::GetInstance().GetActiveScene());

	playMode.Play("place");
	CHECK(IsNear(GetRobot()->GetTransform()->GetLocalPosition(), { 0.f, 0.f }));
	EventCounter counter{};
	EventQueue::GetInstance().NotifyListeners();
	CHECK(counter.Count == 0);
}

TEST("The game is gone when the editor closes")
{
	{
		PlayMode playMode{ CreateGame };
		playMode.Play("place");
		CHECK(TestGame::s_Count == 1);
	}
	CHECK(TestGame::s_Count == 0);
	CHECK(!SceneManager::GetInstance().GetActiveScene());
}

TEST("A game that can't start isn't playing")
{
	PlayMode playMode{ CreateGame };
	CHECK_THROWS(playMode.Play("nowhere"), "no such scene");
	CHECK(!playMode.IsPlaying() && GetTimeOfOneFrame() == 0.f);
}

TEST("Every change can be undone and done again")
{
	WriteScene(g_SceneText);
	SceneEditor editor{};
	editor.Open("edit.scene");
	const Scene& scene{ *SceneManager::GetInstance().GetActiveScene() };
	const GameObject& nest{ *scene.Find("nest") };

	CHECK(!editor.CanUndo() && !editor.HasUnsavedChanges());
	editor.Change(nest, "", "position", "5 5");
	editor.EndStep();
	editor.Change(nest, "", "visible", "no");
	CHECK(GetPosition(nest) == "5 5" && !nest.IsVisible());

	editor.Undo();
	CHECK(GetPosition(nest) == "5 5" && nest.IsVisible());
	editor.Undo();
	CHECK(GetPosition(nest) == "1 2" && !editor.CanUndo() && !editor.HasUnsavedChanges());
	editor.Redo();
	editor.Redo();
	CHECK(GetPosition(nest) == "5 5" && !nest.IsVisible() && !editor.CanRedo());

	// Something new replaces what was undone
	editor.Undo();
	editor.Change(nest, "", "layer", "World");
	CHECK(!editor.CanRedo() && nest.GetRenderLayer() == RenderLayer::World);
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("Dragging something is one step")
{
	WriteScene(g_SceneText);
	SceneEditor editor{};
	editor.Open("edit.scene");
	const Scene& scene{ *SceneManager::GetInstance().GetActiveScene() };
	const GameObject& nest{ *scene.Find("nest") };

	for (const char* position : { "2 2", "3 2", "4 2" })
		editor.Change(nest, "", "position", position);
	editor.EndStep();
	for (const char* position : { "5 2", "4 2" }) // Back to where it was, so nothing happened
		editor.Change(nest, "", "position", position);
	editor.EndStep();

	editor.Undo();
	CHECK(GetPosition(nest) == "1 2" && !editor.CanUndo());
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("Saving changes only the lines of what is different")
{
	WriteScene(g_SceneText);
	SceneEditor editor{};
	editor.Open("edit.scene");
	const Scene& scene{ *SceneManager::GetInstance().GetActiveScene() };
	const auto pTrees{ scene.FindAll("tree") };

	editor.Change(*pTrees[0], "", "position", "12 20");
	editor.Change(*pTrees[0], "Shadow", "width", "30");
	editor.Change(*pTrees[1], "", "layer", "World");
	editor.Change(*pTrees[1], "Shadow", "width", "8");
	CHECK(editor.HasUnsavedChanges() && ReadText("edit.scene") == g_SceneText);

	CHECK(editor.Save() && !editor.HasUnsavedChanges());
	const std::string saved{
		"// The garden\r\n"
		"object tree\r\n"
		"\t// Not too far to the right\r\n"
		"\tposition 12 20\r\n"
		"\tcomponent Shadow\r\n"
		"\t\twidth 30\r\n"
		"\tobject nest\r\n"
		"\t\tposition 1 2\r\n"
		"\r\n"
		"// Another one\r\n"
		"object tree\r\n"
		"\tlayer World\r\n"
		"\tcomponent Shadow\r\n"
		"\t\twidth 8\r\n" };
	CHECK(ReadText("edit.scene") == saved);

	// Undo also works after saving, and then there is something to save again
	editor.Undo();
	CHECK(editor.HasUnsavedChanges());
	while (editor.CanUndo())
		editor.Undo();
	CHECK(editor.Save() && ReadText("edit.scene") == g_SceneText);
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("Objects can be added, copied and deleted, and all of that can be undone")
{
	WriteScene(g_SceneText);
	SceneEditor editor{};
	editor.Open("edit.scene");
	const auto getScene = [] { return SceneManager::GetInstance().GetActiveScene(); };

	editor.Select(getScene()->Find("tree"));
	editor.Duplicate();
	CHECK(getScene()->FindAll("tree").size() == 3 && getScene()->FindAll("nest").size() == 2);
	CHECK(editor.GetSelected() == getScene()->FindAll("tree")[1] && GetPosition(*editor.GetSelected()) == "20 30");
	editor.Change(*editor.GetSelected(), "", PropertyPath::Name, "bush");

	editor.Add("lamp", "Light", { { "glow", "0.5" } }, { 3.f, 4.f });
	CHECK(editor.GetSelected() == getScene()->Find("lamp") && GetPosition(*editor.GetSelected()) == "3 4");

	// The first one has a child, and the changes of the others stay with them
	editor.Select(getScene()->Find("tree"));
	editor.Delete();
	CHECK(!editor.GetSelected() && getScene()->FindAll("tree").size() == 1 && getScene()->FindAll("nest").size() == 1);
	editor.Change(*getScene()->Find("bush"), "Shadow", "width", "9");

	const std::string changed{
		"// The garden\r\n"
		"\r\n"
		"object bush\r\n"
		"\t// Not too far to the right\r\n"
		"\tposition 20 30\r\n"
		"\tcomponent Shadow\r\n"
		"\t\twidth 9\r\n"
		"\tobject nest\r\n"
		"\t\tposition 1 2\r\n"
		"\r\n"
		"// Another one\r\n"
		"object tree\r\n"
		"\tcomponent Shadow\r\n"
		"\r\n"
		"object lamp\r\n"
		"\tposition 3 4\r\n"
		"\tlayer World\r\n"
		"\tcomponent Light\r\n"
		"\t\tglow 0.5\r\n" };
	CHECK(editor.Save() && ReadText("edit.scene") == changed);

	while (editor.CanUndo())
		editor.Undo();
	CHECK(editor.Save() && ReadText("edit.scene") == g_SceneText);
	while (editor.CanRedo())
		editor.Redo();
	CHECK(editor.Save() && ReadText("edit.scene") == changed);
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("An image becomes an object that stands on its position")
{
	WriteImage("block.png", { 10, 10 }, [](int, int) { return Color{ 255, 0, 0, 255 }; });
	WriteScene(g_SceneText);
	SceneEditor editor{};
	editor.Open("edit.scene");
	editor.AddImage("block.png", { 50.f, 60.f });

	const GameObject* pBlock{ editor.GetSelected() };
	CHECK(pBlock && pBlock->GetName() == "block" && GetPosition(*pBlock) == "50 65");
	const auto area{ GetWorldArea(*pBlock) };
	CHECK(area && area->x == 45.f && area->y == 55.f && area->w == 10.f && area->h == 10.f);

	editor.AddImage("missing.png", {});
	CHECK(editor.GetSelected() == pBlock && editor.GetMessage().find("missing.png") != std::string::npos);
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("A text file keeps the ends of its lines, and never loses what another program did")
{
	WriteScene("one\r\ntwo\r\n");
	TextDocument document{ "edit.scene" };
	CHECK(document.GetText() == "one\ntwo\n" && !document.HasUnsavedChanges());

	document.SetText("one\nthree\n");
	CHECK(document.HasUnsavedChanges());
	document.Save();
	CHECK(!document.HasUnsavedChanges() && ReadText("edit.scene") == "one\r\nthree\r\n");

	WriteScene("another\n");
	document.Reload();
	CHECK(document.GetText() == "another\n");

	document.SetText("mine\n");
	WriteScene("theirs\n");
	document.Reload();
	CHECK(document.GetText() == "mine\n");
	CHECK_THROWS(document.Save(), "edit.scene was changed by another program");
	CHECK(ReadText("edit.scene") == "theirs\n");

	WriteScene(std::string{ "a\0b", 3 });
	CHECK_THROWS(TextDocument{ "edit.scene" }, "The editor can't show edit.scene");
}

TEST("Zooming goes in steps, and stops at the ends")
{
	CHECK(GetNextZoom(1.f, 1.f) == 1.5f && GetNextZoom(1.f, -1.f) == 0.75f);
	CHECK(GetNextZoom(1.7f, 1.f) == 2.f && GetNextZoom(1.7f, -1.f) == 1.5f); // After fitting something
	CHECK(GetNextZoom(g_LargestZoom, 1.f) == g_LargestZoom && GetNextZoom(g_SmallestZoom, -1.f) == g_SmallestZoom);
}

TEST("What can't be seen has a marker, unless it belongs to something that can")
{
	Scene scene{ "test" };
	GameObject* pSpot{ scene.CreateGameObject() };
	scene.CreateGameObject()->SetParent(pSpot);
	WriteImage("block.png", { 10, 10 }, [](int, int) { return Color{ 255, 0, 0, 255 }; });
	GameObject* pBlock{ scene.CreateGameObject() };
	pBlock->AddComponent<SpriteComponent>()->SetTexture("block.png");
	scene.CreateGameObject()->SetParent(pBlock);

	const std::vector<GameObject*> pMarkers{ GetMarkers(scene) };
	CHECK(pMarkers.size() == 2 && pMarkers[0] == pSpot && pMarkers[1]->GetParent() == pSpot);
}

TEST("What another program changed shows up when nothing here is unsaved")
{
	WriteScene(g_SceneText);
	SceneEditor editor{};
	editor.Open("edit.scene");
	WriteScene("object house\n");
	editor.Reopen();
	CHECK(SceneManager::GetInstance().GetActiveScene()->Find("house") && !editor.HasUnsavedChanges());
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("Saving never overwrites what another program did")
{
	WriteScene(g_SceneText);
	SceneEditor editor{};
	editor.Open("edit.scene");
	const Scene& scene{ *SceneManager::GetInstance().GetActiveScene() };

	editor.Change(*scene.Find("nest"), "", "position", "5 5");
	WriteScene("// All new\n");
	CHECK(!editor.Save() && editor.HasUnsavedChanges());
	CHECK(editor.GetMessage().find("edit.scene was changed by another program") != std::string::npos);
	CHECK(ReadText("edit.scene") == "// All new\n");
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("The game and the editor both get the changes and the selection from before")
{
	WriteScene(g_SceneText);
	SceneEditor editor{};
	const auto findNest = [] { return SceneManager::GetInstance().GetActiveScene()->Find("nest"); };
	editor.Open("edit.scene");
	editor.Select(findNest());
	editor.Change(*findNest(), "", "position", "5 5");

	// What a game does when it starts
	SceneManager::GetInstance().RemoveAllScenes();
	CHECK(!editor.GetSelected());
	Scene scene{ "game" };
	LoadScene(scene, GetPath("edit.scene"));
	CHECK(GetPosition(*scene.Find("nest")) == "5 5");
	CHECK(editor.GetSelected() == scene.Find("nest"));

	editor.Reopen();
	CHECK(GetPosition(*findNest()) == "5 5" && editor.GetSelected() == findNest());
	editor.Undo();
	CHECK(GetPosition(*findNest()) == "1 2");
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("A scene that can't be opened is empty, with a message")
{
	SceneEditor editor{};
	editor.Open("missing.scene");
	CHECK(SceneManager::GetInstance().GetActiveScene()->GetAllObjects().empty());
	CHECK(editor.GetMessage().find("missing.scene") != std::string::npos);
	SceneManager::GetInstance().RemoveAllScenes();
}

TEST("Only what comes from a scene file can change, and not while the game plays")
{
	WriteScene(g_SceneText);
	SceneEditor editor{};
	Scene scene{ "test" };
	LoadScene(scene, GetPath("edit.scene"));
	GameObject& nest{ *scene.Find("nest") };
	nest.AddComponent<ShadowComponent>();
	CHECK(editor.CanEdit(nest) && editor.CanEdit(*scene.Find("tree"), "Shadow"));
	CHECK(!editor.CanEdit(nest, "Shadow") && !editor.CanEdit(*scene.CreateGameObject()));

	editor.Change(nest, "", "layer", "Sky");
	CHECK(editor.GetMessage() == "there is no layer called Sky" && !editor.CanUndo());

	editor.SetLocked(true);
	editor.Change(nest, "", "position", "5 5");
	CHECK(GetPosition(nest) == "1 2");
}

TEST("A click finds the object in front")
{
	WriteImage("block.png", { 10, 10 }, [](int, int) { return Color{ 255, 0, 0, 255 }; });
	Scene scene{ "test" };
	const auto addBlock = [&scene](RenderLayer layer, const glm::vec2& position)
		{
			GameObject* pObject{ scene.CreateGameObject() };
			pObject->SetRenderLayer(layer);
			pObject->GetTransform()->SetLocalPosition(position);
			pObject->AddComponent<SpriteComponent>()->SetTexture("block.png");
			return pObject;
		};
	const GameObject* pFront{ addBlock(RenderLayer::Foreground, { 5.f, 0.f }) };
	GameObject* pBack{ addBlock(RenderLayer::Background, { 0.f, 0.f }) };

	CHECK(FindObjectAt(scene, { 7.f, 5.f }) == pFront);
	CHECK(FindObjectAt(scene, { 2.f, 5.f }) == pBack);
	CHECK(!FindObjectAt(scene, { 2.f, 15.f }));

	// What is further away moves less when the camera does
	pBack->SetScrollFactor(0.5f);
	scene.GetCamera().SetPosition({ 20.f, 0.f });
	CHECK(FindObjectAt(scene, { -3.f, 5.f }) == pBack);
	CHECK(FindObjectAt(scene, { -13.f, 5.f }) == pFront);

	// The editor shows everything where its file puts it
	scene.SetParallax(false);
	CHECK(FindObjectAt(scene, { -19.f, 5.f }) == pBack);
	const auto area{ GetWorldArea(scene) };
	CHECK(area && area->x == 0.f && area->w == 15.f && area->h == 10.f);
	scene.SetParallax(true);

	pBack->SetVisible(false);
	CHECK(!FindObjectAt(scene, { -3.f, 5.f }));
}
