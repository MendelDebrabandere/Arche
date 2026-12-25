#pragma once
#include <functional>

namespace tyche
{
	class GameObject;
	class Scene;
}
class InteractionComponent;
class PlatformerComponent;
class TransitionComponent;

/**
 * A place seen from the side, with physics: platforms to jump on, and batteries to collect
 */
class Cellar final
{
public:
	static constexpr const char* SceneFile{ "cellar.scene" };

	explicit Cellar(const std::function<void()>& onLeave);

	void Enter();

private:
	void AddPlayer();
	void AddDoor(const std::function<void()>& onLeave);

	void Collect(const tyche::GameObject* pObject);

	tyche::Scene* m_pScene{};
	PlatformerComponent* m_pPlayer{};
	InteractionComponent* m_pDoor{};
	TransitionComponent* m_pTransition{};
	int m_CollectedCount{};
};
