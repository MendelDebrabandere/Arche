#include <fstream>
#include <sstream>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Effects/LightComponent.h"
#include "Tyche/Effects/RainComponent.h"
#include "Tyche/Effects/ShadowComponent.h"
#include "Tyche/Physics/ColliderComponent.h"
#include "Tyche/Rendering/SpriteComponent.h"
#include "Tyche/Scene/ComponentRegistry.h"
#include "Tyche/Scene/PropertyList.h"
#include "Tyche/Scene/Scene.h"
#include "Tyche/Scene/SceneFile.h"
#include "Test.h"

using namespace tyche;
using namespace test;

namespace
{
	// What a game would add
	class HealthComponent final : public Component
	{
	public:
		void DescribeProperties(PropertyList& properties) override { properties.Add("hearts", m_Hearts); }
		int GetHearts() const { return m_Hearts; }

	private:
		int m_Hearts{ 3 };
	};

	class NamelessComponent final : public Component {};

	std::string GetPath(const std::string& file)
	{
		return ResourceManager::GetInstance().GetFullPath(file);
	}

	std::string ReadText(const std::string& file)
	{
		std::ifstream stream{ GetPath(file) };
		std::ostringstream text{};
		text << stream.rdbuf();
		return text.str();
	}

	void Load(Scene& scene, const std::string& text)
	{
		WriteText("test.scene", text);
		LoadScene(scene, GetPath("test.scene"));
	}
}

TEST("A scene file creates objects with components and children")
{
	WriteImage("scene.png", { 8, 4 }, [](int, int) { return Color{ 255, 0, 0, 255 }; });

	Scene scene{ "test" };
	Load(scene,
		"// A comment\n"
		"ambient_light 10 20 30 255\n"
		"\n"
		"object big tree\r\n"
		"\tposition 10.5 -20\n"
		"\tlayer Foreground\n"
		"\tscroll_factor 0.5\n"
		"\tcomponent Sprite\n"
		"\t\tcolumns 2\n"
		"\t\ttexture scene.png\n"
		"\tobject nest\n"
		"\t\tposition 1 2\n"
		"\t\tvisible no\n"
		"\tcomponent Collider\n"
		"\t\tsize 3 4\n"
		"object\n");

	CHECK(IsColor(scene.GetAmbientLight(), { 10, 20, 30, 255 }));
	CHECK(scene.GetAllObjects().size() == 2);

	GameObject* pTree{ scene.Find("big tree") };
	CHECK(IsNear(pTree->GetTransform()->GetLocalPosition(), { 10.5f, -20.f }));
	CHECK(pTree->GetRenderLayer() == RenderLayer::Foreground);
	CHECK(IsNear(pTree->GetScrollFactor(), 0.5f));
	CHECK(IsNear(pTree->GetComponent<SpriteComponent>()->GetSize(), { 4.f, 4.f }));
	CHECK(pTree->HasComponent<ColliderComponent>());

	const GameObject* pNest{ scene.Find("nest") };
	CHECK(pNest->GetParent() == pTree);
	CHECK(!pNest->IsVisible());
	CHECK_THROWS(scene.Find("house"), "house");
}

TEST("It rains in a scene file")
{
	Scene scene{ "test" };
	Load(scene, "object rain\n\tcomponent Rain\n\t\tground 0 100 200 40\n\t\tdrops 30\n");

	PropertyList properties{};
	scene.Find("rain")->GetComponent<RainComponent>()->DescribeProperties(properties);
	CHECK(properties.Find("ground")->Text == "0 100 200 40" && properties.Find("drops")->Text == "30");
}

TEST("Objects can share a name")
{
	Scene scene{ "test" };
	Load(scene, "object tree\nobject bush\n\tobject tree\nobject tree\n");

	CHECK(scene.FindAll("tree").size() == 3);
	CHECK(scene.FindAll("house").empty());
}

TEST("A saved scene is the same when it is loaded again")
{
	ComponentRegistry::GetInstance().Register<HealthComponent>("Health");

	Scene scene{ "test" };
	Load(scene,
		"ambient_light 90 80 70 255\n"
		"object lamp\n"
		"\tposition 0.1 -7\n"
		"\tlayer World\n"
		"\tcomponent Light\n"
		"\t\tcolor 255 200 100 180\n"
		"\t\tflicker 0.25\n"
		"\tcomponent Health\n"
		"\t\thearts 5\n"
		"\tobject cable\n"
		"\t\tcomponent Shadow\n");
	SaveScene(scene, GetPath("saved.scene"));

	Scene loaded{ "loaded" };
	LoadScene(loaded, GetPath("saved.scene"));
	SaveScene(loaded, GetPath("again.scene"));

	const std::string text{ ReadText("saved.scene") };
	CHECK(text == ReadText("again.scene"));
	CHECK(text.find("position 0.1 -7\n") != std::string::npos);
	CHECK(text.find("\t\thearts 5\n") != std::string::npos);
	CHECK(text.find("glow") == std::string::npos); // It still has its normal value
	CHECK(loaded.Find("lamp")->GetComponent<HealthComponent>()->GetHearts() == 5);
	CHECK(loaded.Find("cable")->HasComponent<ShadowComponent>());
}

TEST("A mistake in a scene file says where it is")
{
	Scene scene{ "test" };
	CHECK_THROWS(LoadScene(scene, "missing.scene"), "missing.scene");
	CHECK_THROWS(Load(scene, "object a\n\tcomponent Lamp\n"), "test.scene line 2: component: there is no component called Lamp");
	CHECK_THROWS(Load(scene, "object a\n\tcomponent Shadow\n\t\theight 3\n"), "line 3: height: doesn't exist here");
	CHECK_THROWS(Load(scene, "object a\n\tposition 3\n"), "line 2: position: needs 2 numbers");
	CHECK_THROWS(Load(scene, "object a\n\tposition 3 4 5\n"), "needs 2 numbers");
	CHECK_THROWS(Load(scene, "ambient_light 300 0 0 255\n"), "needs a color");
	CHECK_THROWS(Load(scene, "object a\n\tlayer Sky\n"), "no layer called Sky");
	CHECK_THROWS(Load(scene, "object a\n\t\tposition 3 4\n"), "line 2: position: has too many tabs");
	CHECK_THROWS(Load(scene, "\tobject a\n"), "line 1: object: has too many tabs");
	CHECK_THROWS(Load(scene, "object a\n\tcomponent Sprite\n\t\trows 0\n"), "needs at least 1");
}

TEST("A scene with a component that has no name can't be saved")
{
	Scene scene{ "test" };
	scene.CreateGameObject()->AddComponent<NamelessComponent>();
	CHECK_THROWS(SaveScene(scene, GetPath("nameless.scene")), "NamelessComponent");
}
