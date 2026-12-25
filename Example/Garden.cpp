#include "Garden.h"

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/Timer.h"
#include "Arche/Dialogue/DialogueBoxComponent.h"
#include "Arche/Dialogue/DialogueComponent.h"
#include "Arche/Effects/ParticleComponent.h"
#include "Arche/Effects/RainComponent.h"
#include "Arche/Events/EventQueue.h"
#include "Arche/Movement/CrowdWalkerComponent.h"
#include "Arche/Movement/WalkComponent.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Scene/CameraComponent.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Scene/SceneFile.h"
#include "Arche/Scene/SceneManager.h"
#include "BatteryComponent.h"
#include "Controls.h"
#include "InteractionComponent.h"
#include "LiveReloadComponent.h"
#include "Style.h"
#include "TransitionComponent.h"

using namespace arche;

namespace
{
	constexpr glm::vec2 g_WorldSize{ 720.f, 270.f };
	constexpr FloatRect g_WalkArea{ 12.f, 104.f, 696.f, 158.f };
	constexpr Rect g_Pool{ 250, 182, 220, 58 };
}

Garden::Garden(const std::function<void()>& onLeave)
	: m_pScene{ SceneManager::GetInstance().CreateScene("Garden") }
{
	AddPlaces();
	AddPeople();
	AddLadybugs();
	AddHatch(onLeave);
	AddWeather();
	AddDialogue();

	// Added last, because it covers everything
	GameObject* pTransition{ m_pScene->CreateGameObject() };
	pTransition->SetName("transition");
	pTransition->SetRenderLayer(RenderLayer::Interface);
	m_pTransition = pTransition->AddComponent<TransitionComponent>();

	EventQueue::GetInstance().AddListener(this);
}

Garden::~Garden()
{
	EventQueue::GetInstance().RemoveListener(this);
}

void Garden::Enter()
{
	SceneManager::GetInstance().SetActiveScene(m_pScene);
	m_pTransition->Enter();

	const auto walk = [this](const glm::vec2& direction)
		{
			return [this, direction] { if (!IsBusy()) m_pPlayer->Walk(direction); };
		};
	controls::Reset();
	controls::OnHold({ Key::Left, Key::A }, walk({ -1.f, 0.f }));
	controls::OnHold({ Key::Right, Key::D }, walk({ 1.f, 0.f }));
	controls::OnHold({ Key::Up, Key::W }, walk({ 0.f, -1.f }));
	controls::OnHold({ Key::Down, Key::S }, walk({ 0.f, 1.f }));
	controls::OnPress({ Key::Up, Key::W }, [this] { m_pBox->MoveSelection(-1); });
	controls::OnPress({ Key::Down, Key::S }, [this] { m_pBox->MoveSelection(1); });
	controls::OnPress({ Key::E, Key::Space }, [this] { Interact(); });
}

void Garden::OnEvent(const Event& event)
{
	if (event.name != BatteryComponent::CollectedEvent) return;

	DialogueMemory& memory{ m_pDialogue->GetMemory() };
	memory.Set("batteries", memory.Get("batteries") + 1);
}

void Garden::AddPlaces()
{
	LoadScene(*m_pScene, ResourceManager::GetInstance().GetFullPath(SceneFile));

	for (GameObject* pTree : m_pScene->FindAll("tree"))
	{
		const glm::vec2& position{ pTree->GetTransform()->GetWorldPosition() };
		m_Obstacles.push_back({ position.x - 5.f, position.y - 4.f, 10.f, 6.f });
	}
	const glm::vec2& machine{ m_pScene->Find("machine")->GetTransform()->GetWorldPosition() };
	m_Obstacles.push_back({ machine.x, machine.y + 32.f, 36.f, 13.f });

	// Only the water, so that people can stand on the edge and see themselves
	m_Obstacles.push_back({ static_cast<float>(g_Pool.x), static_cast<float>(g_Pool.y), static_cast<float>(g_Pool.w), static_cast<float>(g_Pool.h) });
}

void Garden::AddPeople()
{
	m_pPlayer = AddWalker(*m_pScene->Find("robot"), 4);
	m_pPlayer->SetSpeed(1.3f);
	const auto pCamera{ m_pPlayer->GetOwner()->AddComponent<CameraComponent>() };
	pCamera->SetWorldSize(g_WorldSize);
	pCamera->SetSpeed(6.f);

	m_pFern = AddWalker(*m_pScene->Find("fern"), 4);
	m_pFern->Face(WalkDirection::Left);
	const auto pInteraction{ m_pFern->GetOwner()->AddComponent<InteractionComponent>() };
	pInteraction->Setup(m_pPlayer->GetOwner(), 26.f, [this] { return IsBusy(); }, [this] { Talk(); });
	m_pInteractions.push_back(pInteraction);

	const glm::vec2 nextToMachine{ -10.f, 54.f };
	m_Spots["home"] = m_pFern->GetOwner()->GetTransform()->GetWorldPosition();
	m_Spots["machine"] = m_pScene->Find("machine")->GetTransform()->GetWorldPosition() + nextToMachine;
}

void Garden::AddLadybugs()
{
	float direction{ 1.f };
	for (GameObject* pLadybug : m_pScene->FindAll("ladybug"))
	{
		const auto pWalk{ AddWalker(*pLadybug, 2) };
		pWalk->SetSpeed(0.35f);

		const auto pCrowdWalker{ pWalk->GetOwner()->AddComponent<CrowdWalkerComponent>() };
		pCrowdWalker->Setup(g_WalkArea.x, g_WalkArea.x + g_WalkArea.w, direction);
		pCrowdWalker->AddToAvoid(m_pPlayer->GetOwner());
		pCrowdWalker->AddToAvoid(m_pFern->GetOwner());
		direction = -direction;
	}
}

void Garden::AddHatch(const std::function<void()>& onLeave)
{
	const auto pInteraction{ m_pScene->Find("hatch")->AddComponent<InteractionComponent>() };
	pInteraction->Setup(m_pPlayer->GetOwner(), 18.f, [this] { return IsBusy(); }, [this, onLeave] { m_pTransition->Leave(onLeave); });
	m_pInteractions.push_back(pInteraction);
}

void Garden::AddWeather()
{
	GameObject* pRain{ m_pScene->CreateGameObject() };
	pRain->SetName("rain");
	pRain->SetRenderLayer(RenderLayer::Foreground);
	m_pRain = pRain->AddComponent<RainComponent>();
}

void Garden::AddDialogue()
{
	GameObject* pObject{ m_pScene->CreateGameObject() };
	pObject->SetName("dialogue");
	pObject->SetRenderLayer(RenderLayer::Interface);
	m_pDialogue = pObject->AddComponent<DialogueComponent>();

	const auto pPortrait{ std::make_shared<DialoguePortrait>() };
	pPortrait->pFaces = ResourceManager::GetInstance().LoadTexture("fern_portrait.png");
	pPortrait->Expressions = { "happy", "worried" };
	m_pDialogue->AddSpeaker("FERN", { .Name = "Fern", .TextColor = style::Box.Text, .Accent = { 60, 127, 88, 255 }, .pPortrait = pPortrait });
	m_pDialogue->AddSpeaker("NARRATOR", { .TextColor = style::Box.Text, .Accent = style::Box.Border });

	AddTextStyles();
	AddCommands();
	m_pDialogue->SetScript(DialogueScript{ { ResourceManager::GetInstance().GetFullPath("garden.txt") } });
	m_pDialogue->Start("start");
	GameObject* pLiveReload{ m_pScene->CreateGameObject() };
	pLiveReload->SetName("live reload");
	pLiveReload->AddComponent<LiveReloadComponent>()->SetDialogue(m_pDialogue);

	DialogueStyle look{};
	look.pFont = style::GetFont();
	look.Box = style::Box;
	look.Choice = style::Choice;
	look.SelectedChoice = style::Box;
	look.Name = { 255, 248, 231, 255 };
	look.Emphasis = { 198, 91, 60, 255 };
	look.Chooser = "FERN";
	m_pBox = pObject->AddComponent<DialogueBoxComponent>();
	m_pBox->SetStyle(look);
}

void Garden::AddTextStyles()
{
	m_pDialogue->AddTextStyle("broken", { .Color = Color{ 200, 50, 50, 255 }, .Motion = TextMotion::Flicker, .Speed = 0.4f });
	m_pDialogue->AddTextStyle("thanks", { .Color = Color{ 40, 140, 80, 255 }, .Motion = TextMotion::Bounce, .Speed = 0.6f });
	m_pDialogue->AddTextStyle("rumble", { .Color = Color{ 198, 91, 60, 255 }, .Motion = TextMotion::Shake, .Speed = 0.6f });
	m_pDialogue->AddTextStyle("rain", { .Color = Color{ 40, 110, 200, 255 }, .Motion = TextMotion::Wave });

	// The colors of the flowers
	m_pDialogue->AddTextStyle("red", { .Color = Color{ 215, 60, 100, 255 }, .Motion = TextMotion::Wave });
	m_pDialogue->AddTextStyle("yellow", { .Color = Color{ 205, 140, 0, 255 }, .Motion = TextMotion::Wave });
	m_pDialogue->AddTextStyle("purple", { .Color = Color{ 135, 75, 200, 255 }, .Motion = TextMotion::Wave });
}

// A command returns when the dialogue can go on, or nothing when it doesn't have to wait
void Garden::AddCommands()
{
	using Arguments = std::vector<std::string>;
	using Condition = DialogueComponent::Condition;

	m_pDialogue->AddCommand("remember", [this](const Arguments& arguments)
		{
			m_pDialogue->GetMemory().Set(arguments.at(0));
			return Condition{};
		});
	m_pDialogue->AddCommand("walk", [this](const Arguments& arguments)
		{
			m_pFern->WalkTo(m_Spots.at(arguments.at(0)));
			return [this] { return m_pFern->HasArrived(); };
		});
	m_pDialogue->AddCommand("wait", [](const Arguments& arguments)
		{
			const float end{ Time::GetInstance().GetTotal() + std::stof(arguments.at(0)) };
			return [end] { return Time::GetInstance().GetTotal() >= end; };
		});
	// How close the camera gets to Fern, and in how many seconds
	m_pDialogue->AddCommand("zoom", [this](const Arguments& arguments)
		{
			constexpr glm::vec2 toFace{ 0.f, -12.f };
			const glm::vec2 focus{ m_pFern->GetOwner()->GetTransform()->GetWorldPosition() + toFace };
			m_pScene->GetCamera().ZoomTo(std::stof(arguments.at(0)), focus, std::stof(arguments.at(1)));
			return Condition{};
		});
	m_pDialogue->AddCommand("rain", [this](const Arguments&)
		{
			StartRain();
			return Condition{};
		});
}

WalkComponent* Garden::AddWalker(GameObject& object, int frameCount) const
{
	const auto pWalk{ object.AddComponent<WalkComponent>() };
	pWalk->SetAnimation(frameCount, 0.13f);
	pWalk->SetBounds(g_WalkArea);
	pWalk->SetObstacles(m_Obstacles);
	pWalk->Face(WalkDirection::Down);
	return pWalk;
}

void Garden::Interact() const
{
	if (m_pDialogue->IsPlaying())
	{
		m_pBox->Confirm();
		return;
	}
	for (const InteractionComponent* pInteraction : m_pInteractions)
		pInteraction->Interact();
}

void Garden::Talk()
{
	const bool isPlayerLeft{ m_pPlayer->GetOwner()->GetTransform()->GetWorldPosition().x < m_pFern->GetOwner()->GetTransform()->GetWorldPosition().x };
	m_pFern->Face(isPlayerLeft ? WalkDirection::Left : WalkDirection::Right);
	m_pDialogue->Start("fern");
}

void Garden::StartRain()
{
	m_pRain->Start({ 0.f, g_WalkArea.y, g_WorldSize.x, g_WalkArea.h }, 320);
	m_pScene->GetCamera().Shake(2.5f, 1.f);
	m_pScene->SetAmbientLight({ 186, 202, 226, 255 }, 3.f); // The clouds make everything darker and colder
	m_pScene->Find("steam")->GetComponent<ParticleComponent>()->SetPlaying(true);

	// Each flower opens, and then stays like that
	for (const GameObject* pFlower : m_pScene->FindAll("flower"))
	{
		const auto pSprite{ pFlower->GetComponent<SpriteComponent>() };
		SpriteAnimation flower{ pSprite->GetAnimation() };
		++flower.FirstFrame;
		pSprite->Play(flower);
	}
}

bool Garden::IsBusy() const
{
	return m_pDialogue->IsPlaying() || m_pTransition->IsBusy();
}
