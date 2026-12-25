#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <glm/vec2.hpp>

#include "Arche/Core/Rect.h"

#include "Arche/Events/EventListener.h"

namespace arche
{
	class DialogueBoxComponent;
	class DialogueComponent;
	class GameObject;
	class RainComponent;
	class Scene;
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
	static constexpr const char* SceneFile{ "garden.scene" };

	explicit Garden(const std::function<void()>& onLeave);
	~Garden() override;

	void Enter();

	void OnEvent(const arche::Event& event) override;

private:
	void AddPlaces();
	void AddPeople();
	void AddLadybugs();
	void AddHatch(const std::function<void()>& onLeave);
	void AddWeather();
	void AddDialogue();
	void AddTextStyles();
	void AddCommands();

	arche::WalkComponent* AddWalker(arche::GameObject& object, int frameCount) const;

	void Interact() const;
	void Talk();
	void StartRain();
	// The player can't walk now
	bool IsBusy() const;

	arche::Scene* m_pScene{};
	arche::WalkComponent* m_pPlayer{};
	arche::WalkComponent* m_pFern{};
	std::vector<InteractionComponent*> m_pInteractions{};
	std::vector<arche::FloatRect> m_Obstacles{};
	std::map<std::string, glm::vec2> m_Spots{}; // Where the dialogue can send someone

	arche::RainComponent* m_pRain{};
	arche::DialogueComponent* m_pDialogue{};
	arche::DialogueBoxComponent* m_pBox{};
	TransitionComponent* m_pTransition{};
};
