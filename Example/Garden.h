#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <glm/vec2.hpp>

#include "Tyche/Core/Rect.h"

#include "Tyche/Events/EventListener.h"

namespace tyche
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
class Garden final : public tyche::EventListener
{
public:
	static constexpr const char* SceneFile{ "garden.scene" };
	static constexpr const char* DialogueFile{ "garden.txt" };

	explicit Garden(const std::function<void()>& onLeave);
	~Garden() override;

	void Enter();
	// Goes on in the middle of the conversation, for the editor
	void StartDialogue(const std::string& section, size_t step) const;

	// Everyone who talks here, and the styles of their words
	static void AddCast(tyche::DialogueComponent& dialogue);

	void OnEvent(const tyche::Event& event) override;

private:
	void AddPlaces();
	void AddPeople();
	void AddLadybugs();
	void AddHatch(const std::function<void()>& onLeave);
	void AddWeather();
	void AddDialogue();
	static void AddTextStyles(tyche::DialogueComponent& dialogue);
	void AddCommands();

	tyche::WalkComponent* AddWalker(tyche::GameObject& object, int frameCount) const;

	void Interact() const;
	void Talk();
	void StartRain();
	// The player can't walk now
	bool IsBusy() const;

	tyche::Scene* m_pScene{};
	tyche::WalkComponent* m_pPlayer{};
	tyche::WalkComponent* m_pFern{};
	std::vector<InteractionComponent*> m_pInteractions{};
	std::vector<tyche::FloatRect> m_Obstacles{};
	std::map<std::string, glm::vec2> m_Spots{}; // Where the dialogue can send someone

	tyche::RainComponent* m_pRain{};
	tyche::DialogueComponent* m_pDialogue{};
	tyche::DialogueBoxComponent* m_pBox{};
	TransitionComponent* m_pTransition{};
};
