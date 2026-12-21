#include "SceneSwapper.h"

#include "AvatarComponent.h"
#include "BubbleComponent.h"
#include "EnemyComponent.h"
#include "EventQueue.h"
#include "FoodComponent.h"
#include "HealthDisplay.h"
#include "HighScoreScene.h"
#include "LevelLoader.h"
#include "MainMenuScene.h"
#include "PlayerMaitaComponent.h"
#include "SceneManager.h"
#include "ScoreDisplay.h"
#include "ServiceLocator.h"
#include "SoundSystem.h"

using namespace dae;



void SceneSwapper::Init()
{
	MainMenuScene::Create();

	EventQueue::GetInstance().AddListener(this);
}


void SceneSwapper::SkipLevel()
{
	if (m_State == GameState::SinglePlayer ||
		m_State == GameState::Coop || 
		m_State == GameState::Versus)
	{
		auto& sceneManager = SceneManager::GetInstance();
		auto* pGameScene = sceneManager.GetActiveScene();
		auto& name = pGameScene->GetName();

		//Remove everything except the players and their score and health
		auto& objVec = pGameScene->GetAllObjects();
		objVec.erase(std::remove_if(objVec.begin(), objVec.end(), [](std::unique_ptr<dae::GameObject>& go) {
			return (go->GetComponent<AvatarComponent>() == nullptr &&
				go->GetComponent<PlayerMaitaComponent>() == nullptr &&
				go->GetComponent<ScoreDisplay>() == nullptr &&
				go->GetComponent<HealthDisplay>() == nullptr);
			}), objVec.end());

		//keep inputs since the players dont get deleted
		//dae::InputManager::GetInstance().RemoveAllInputs();

		if (std::isdigit(name[0]))
		{
			int levelNr = std::stoi(name);

			if (levelNr < 3)
			{
				pGameScene->SetName(std::to_string(levelNr + 1));
				LevelLoader::LoadLevel(pGameScene, levelNr + 1);
				sceneManager.SetActiveScene(pGameScene);

				//remove all enemies, since we dont want other enemies in versus mode
				if (m_State == GameState::Versus)
				{
					for (auto& go : pGameScene->GetAllObjects())
					{
						if (go->GetComponent<EnemyComponent>())
							go->Destroy();
					}
				}
			}
			else
			{
				if (m_State == GameState::SinglePlayer || m_State == GameState::Coop)
				{
					HighScoreScene::Create();
					m_State = GameState::SetHighScore;
				}
				else
				{
					MainMenuScene::Create();
					m_State = GameState::Menu;
				}
			}
		}
	}
}

void SceneSwapper::OnEvent(const dae::Event& e)
{
	//PLAYER DIED
	if (e.name ==  "PlayerDied")
	{
		//Both players can die in the same frame, but the game only ends once
		if (m_State == GameState::Menu || m_State == GameState::SetHighScore)
			return;

		dae::ServiceLocator::GetSoundSystem().ToggleMusic(false);
		
		if (m_State == GameState::SinglePlayer || m_State == GameState::Coop)
		{
			HighScoreScene::Create();
			m_State = GameState::SetHighScore;
		}
		else
		{
			MainMenuScene::Create();
			m_State = GameState::Menu;
		}
	}



	//PICKED UP SCORE
	else if (e.name == "FoodCompDestroyed")
	{
		if (m_State == GameState::Coop || m_State == GameState::SinglePlayer)
		{
			bool canChangeLevel{ true };
			//Check if it should change the scene to next level
			for (auto& object : dae::SceneManager::GetInstance().GetActiveScene()->GetAllObjects())
			{
				//dont change when there are still enemies
				if (object->HasComponent<EnemyComponent>())
				{
					canChangeLevel = false;
					break;
				}

				//dont change when there are still foods
				if (object->HasComponent<FoodComponent>())
				{
					canChangeLevel = false;
					break;
				}

				//dont change when there are still bubbles with enemies in them
				if (object->HasComponent<BubbleComponent>())
				{
					auto bubbleComponent = object->GetComponent<BubbleComponent>();
					if (bubbleComponent->GetState() == BubbleComponent::BubbleState::EnemyDying ||
						bubbleComponent->HasEnemyInside())
					{
						canChangeLevel = false;
						break;
					}
				}
			}

			//you can change the game mode now
			if (canChangeLevel)
			{
				SkipLevel();
			}
		}
	}


}

