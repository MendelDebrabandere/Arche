#include "Garden.h"

#include <map>
#include <SDL_keycode.h>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/Timer.h"
#include "Arche/Dialogue/DialogueBoxComponent.h"
#include "Arche/Dialogue/DialogueComponent.h"
#include "Arche/Effects/FadeComponent.h"
#include "Arche/Effects/RainComponent.h"
#include "Arche/Effects/ReflectionComponent.h"
#include "Arche/Effects/ShadowComponent.h"
#include "Arche/Events/EventQueue.h"
#include "Arche/Movement/CrowdWalkerComponent.h"
#include "Arche/Movement/WalkComponent.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Rendering/TextureComponent.h"
#include "Arche/Scene/CameraComponent.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Scene/SceneManager.h"
#include "BatteryComponent.h"
#include "Controls.h"
#include "InteractionComponent.h"
#include "Style.h"
#include "TransitionComponent.h"

using namespace arche;

namespace
{
	constexpr glm::vec2 g_WorldSize{ 720.f, 270.f };
	constexpr SDL_FRect g_WalkArea{ 12.f, 104.f, 696.f, 158.f };
	constexpr SDL_Rect g_Pool{ 250, 182, 220, 58 };

	// Places that the dialogue can send someone to
	const std::map<std::string, glm::vec2> g_Spots{ { "home", { 560.f, 168.f } }, { "machine", { 594.f, 152.f } } };
}

Garden::Garden(const std::function<void()>& onLeave)
	: m_pScene{ SceneManager::GetInstance().CreateScene("Garden") }
{
	AddBackground();
	AddPlants();
	AddPeople();
	AddLadybugs();
	AddHatch(onLeave);
	AddWeather();
	AddDialogue();

	// Added last, because it covers everything
	GameObject* pTransition{ m_pScene->CreateGameObject() };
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
	controls::OnHold({ SDLK_LEFT, SDLK_a }, walk({ -1.f, 0.f }));
	controls::OnHold({ SDLK_RIGHT, SDLK_d }, walk({ 1.f, 0.f }));
	controls::OnHold({ SDLK_UP, SDLK_w }, walk({ 0.f, -1.f }));
	controls::OnHold({ SDLK_DOWN, SDLK_s }, walk({ 0.f, 1.f }));
	controls::OnPress({ SDLK_UP, SDLK_w }, [this] { m_pBox->MoveSelection(-1); });
	controls::OnPress({ SDLK_DOWN, SDLK_s }, [this] { m_pBox->MoveSelection(1); });
	controls::OnPress({ SDLK_e, SDLK_SPACE }, [this] { Interact(); });
}

void Garden::OnEvent(const Event& event)
{
	if (event.name != BatteryComponent::CollectedEvent) return;

	DialogueMemory& memory{ m_pDialogue->GetMemory() };
	memory.Set("batteries", memory.Get("batteries") + 1);
}

void Garden::AddBackground()
{
	Renderer::GetInstance().SetBackgroundColor({ 190, 232, 240, 255 });

	// What is further away scrolls slower
	AddPicture("hills_far.png", { 0.f, 32.f })->SetScrollFactor(0.3f);
	AddPicture("hills_near.png", { 0.f, 50.f })->SetScrollFactor(0.6f);
	AddPicture("garden.png", { 0.f, 90.f });
}

void Garden::AddPlants()
{
	for (const glm::vec2& position : { glm::vec2{ 36.f, 134.f }, { 330.f, 122.f }, { 486.f, 128.f }, { 694.f, 136.f }, { 96.f, 240.f }, { 212.f, 262.f }, { 640.f, 252.f } })
	{
		GameObject* pTree{ m_pScene->CreateGameObject() };
		pTree->SetRenderLayer(RenderLayer::World);
		pTree->GetTransform()->SetLocalPosition(position);
		pTree->AddComponent<ShadowComponent>()->SetWidth(26);

		const auto pSprite{ pTree->AddComponent<SpriteComponent>() };
		pSprite->SetTexture("tree.png");
		pSprite->SetRenderOffset({ -24.f, -58.f });
		m_Obstacles.push_back({ position.x - 5.f, position.y - 4.f, 10.f, 6.f });
	}

	int kind{};
	for (const glm::vec2& position : { glm::vec2{ 84.f, 122.f }, { 112.f, 128.f }, { 236.f, 126.f }, { 262.f, 120.f }, { 390.f, 124.f }, { 418.f, 119.f }, { 540.f, 122.f }, { 566.f, 128.f },
										{ 30.f, 200.f }, { 62.f, 214.f }, { 150.f, 206.f }, { 178.f, 222.f }, { 226.f, 200.f }, { 500.f, 204.f }, { 526.f, 226.f }, { 560.f, 210.f }, { 588.f, 236.f }, { 680.f, 204.f } })
	{
		constexpr int kindCount{ 3 };
		GameObject* pFlower{ m_pScene->CreateGameObject() };
		pFlower->SetRenderLayer(RenderLayer::World);
		pFlower->GetTransform()->SetLocalPosition(position);

		const auto pSprite{ pFlower->AddComponent<SpriteComponent>() };
		pSprite->SetTexture("flowers.png");
		pSprite->SetRenderOffset({ -6.f, -14.f });
		pSprite->Play({ .Rows = kindCount, .Columns = 2, .FirstFrame = kind++ % kindCount * 2, .FrameCount = 1 });
		m_pFlowers.push_back(pSprite);
	}

	// Only the water, so that people can stand on the edge and see themselves
	m_Obstacles.push_back({ static_cast<float>(g_Pool.x), static_cast<float>(g_Pool.y), static_cast<float>(g_Pool.w), static_cast<float>(g_Pool.h) });
}

void Garden::AddPeople()
{
	GameObject* pMachine{ AddPicture("machine.png", { 604.f, 98.f }) };
	pMachine->SetRenderLayer(RenderLayer::Background);
	m_Obstacles.push_back({ 604.f, 130.f, 36.f, 13.f });

	m_pPlayer = AddWalker("robot.png", { 130.f, 156.f }, 4);
	m_pPlayer->SetSpeed(1.3f);
	m_pPlayer->GetOwner()->AddComponent<CameraComponent>()->SetWorldSize(g_WorldSize);

	m_pFern = AddWalker("fern.png", g_Spots.at("home"), 4);
	m_pFern->Face(WalkDirection::Left);
	const auto pInteraction{ m_pFern->GetOwner()->AddComponent<InteractionComponent>() };
	pInteraction->Setup(m_pPlayer->GetOwner(), 26.f, [this] { return IsBusy(); }, [this] { Talk(); });
	m_pInteractions.push_back(pInteraction);
}

void Garden::AddLadybugs()
{
	float direction{ 1.f };
	for (const glm::vec2& position : { glm::vec2{ 240.f, 146.f }, { 420.f, 172.f }, { 600.f, 180.f }, { 80.f, 166.f } })
	{
		const auto pWalk{ AddWalker("ladybug.png", position, 2) };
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
	GameObject* pHatch{ m_pScene->CreateGameObject() };
	pHatch->GetTransform()->SetLocalPosition(176.f, 122.f);

	const auto pSprite{ pHatch->AddComponent<SpriteComponent>() };
	pSprite->SetTexture("hatch.png");
	pSprite->SetRenderOffset({ -15.f, -14.f });

	const auto pInteraction{ pHatch->AddComponent<InteractionComponent>() };
	pInteraction->Setup(m_pPlayer->GetOwner(), 18.f, [this] { return IsBusy(); }, [this, onLeave] { m_pTransition->Leave(onLeave); });
	m_pInteractions.push_back(pInteraction);
}

void Garden::AddWeather()
{
	GameObject* pRain{ m_pScene->CreateGameObject() };
	pRain->SetRenderLayer(RenderLayer::Foreground);
	m_pRain = pRain->AddComponent<RainComponent>();

	GameObject* pClouds{ m_pScene->CreateGameObject() };
	pClouds->SetRenderLayer(RenderLayer::Interface);
	m_pClouds = pClouds->AddComponent<FadeComponent>();
}

void Garden::AddDialogue()
{
	GameObject* pObject{ m_pScene->CreateGameObject() };
	pObject->SetRenderLayer(RenderLayer::Interface);
	m_pDialogue = pObject->AddComponent<DialogueComponent>();

	const auto pPortrait{ std::make_shared<DialoguePortrait>() };
	pPortrait->pFaces = ResourceManager::GetInstance().LoadTexture("fern_portrait.png");
	pPortrait->Expressions = { "happy", "worried" };
	m_pDialogue->AddSpeaker("FERN", { .Name = "Fern", .TextColor = style::Box.Text, .Accent = { 60, 127, 88, 255 }, .pPortrait = pPortrait });
	m_pDialogue->AddSpeaker("NARRATOR", { .TextColor = style::Box.Text, .Accent = style::Box.Border });
	m_pDialogue->AddTextStyle("happy", { .Motion = TextMotion::Wave });

	AddCommands();
	m_pDialogue->SetScript(DialogueScript{ { ResourceManager::GetInstance().GetFullPath("garden.txt") } });
	m_pDialogue->Start("start");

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
			m_pFern->WalkTo(g_Spots.at(arguments.at(0)));
			return [this] { return m_pFern->HasArrived(); };
		});
	m_pDialogue->AddCommand("wait", [](const Arguments& arguments)
		{
			const float end{ Time::GetInstance().GetTotal() + std::stof(arguments.at(0)) };
			return [end] { return Time::GetInstance().GetTotal() >= end; };
		});
	m_pDialogue->AddCommand("rain", [this](const Arguments&)
		{
			StartRain();
			return Condition{};
		});
}

GameObject* Garden::AddPicture(const std::string& file, const glm::vec2& position)
{
	GameObject* pPicture{ m_pScene->CreateGameObject() };
	pPicture->GetTransform()->SetLocalPosition(position);
	pPicture->AddComponent<TextureComponent>()->SetTexture(ResourceManager::GetInstance().LoadTexture(file));
	return pPicture;
}

WalkComponent* Garden::AddWalker(const std::string& file, const glm::vec2& position, int frameCount)
{
	GameObject* pWalker{ m_pScene->CreateGameObject() };
	pWalker->SetRenderLayer(RenderLayer::World);
	pWalker->GetTransform()->SetLocalPosition(position);

	// The components are drawn in this order, so the sprite covers its own reflection and shadow
	const auto pReflection{ pWalker->AddComponent<ReflectionComponent>() };
	pReflection->SetSurface(g_Pool);
	pReflection->SetStrength(0.7f);
	const auto pShadow{ pWalker->AddComponent<ShadowComponent>() };

	const auto pSprite{ pWalker->AddComponent<SpriteComponent>() };
	pSprite->SetTexture(file);
	const auto pWalk{ pWalker->AddComponent<WalkComponent>() };
	pWalk->SetAnimation(frameCount, 0.13f);
	pWalk->SetBounds(g_WalkArea);
	pWalk->SetObstacles(m_Obstacles);
	pWalk->Face(WalkDirection::Down);

	const glm::vec2 size{ pSprite->GetSize() };
	pSprite->SetRenderOffset({ -size.x / 2.f, -size.y });
	pShadow->SetWidth(static_cast<int>(size.x) - 4);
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
	m_pClouds->FadeTo(0.2f, 1.5f);

	// Each flower opens, and then stays like that
	constexpr int kindCount{ 3 };
	for (size_t i{}; i < m_pFlowers.size(); ++i)
		m_pFlowers[i]->Play({ .Rows = kindCount, .Columns = 2, .FirstFrame = static_cast<int>(i) % kindCount * 2 + 1, .FrameCount = 1 });
}

bool Garden::IsBusy() const
{
	return m_pDialogue->IsPlaying() || m_pTransition->IsBusy();
}
