#pragma once
#include <functional>
#include <string>
#include <vector>
#include <glm/vec2.hpp>

#include "Arche/Core/Rect.h"

#include "Arche/Events/EventListener.h"

namespace arche
{
	class DialogueBoxComponent;
	class DialogueComponent;
	class FadeComponent;
	class GameObject;
	class RainComponent;
	class Scene;
	class SpriteComponent;
	class WalkComponent;
}
class InteractionComponent;
class TransitionComponent;

/**
 * A place seen from above, with someone to talk to, reflections in a pool, and rain when the player has earned it
 */
class Garden final : public arche::EventListener
{
public:
	explicit Garden(const std::function<void()>& onLeave);
	~Garden() override;

	void Enter();

	void OnEvent(const arche::Event& event) override;

private:
	void AddBackground();
	void AddPlants();
	void AddPeople();
	void AddLadybugs();
	void AddHatch(const std::function<void()>& onLeave);
	void AddWeather();
	void AddDialogue();
	void AddCommands();

	arche::GameObject* AddPicture(const std::string& file, const glm::vec2& position);
	arche::WalkComponent* AddWalker(const std::string& file, const glm::vec2& position, int frameCount);

	void Interact() const;
	void Talk();
	void StartRain();
	// The player can't walk now
	bool IsBusy() const;

	arche::Scene* m_pScene{};
	arche::WalkComponent* m_pPlayer{};
	arche::WalkComponent* m_pFern{};
	std::vector<InteractionComponent*> m_pInteractions{};
	std::vector<arche::SpriteComponent*> m_pFlowers{};
	std::vector<arche::FloatRect> m_Obstacles{};

	arche::RainComponent* m_pRain{};
	arche::FadeComponent* m_pClouds{};
	arche::DialogueComponent* m_pDialogue{};
	arche::DialogueBoxComponent* m_pBox{};
	TransitionComponent* m_pTransition{};
};
