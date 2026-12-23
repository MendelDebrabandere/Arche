#pragma once
#include <functional>
#include <glm/vec2.hpp>

namespace arche
{
	struct Color;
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
	explicit Cellar(const std::function<void()>& onLeave);

	void Enter();

private:
	void AddLight(arche::GameObject* pParent, const glm::vec2& position, const glm::vec2& size, const arche::Color& color) const;
	void AddWall(const glm::vec2& position, const glm::vec2& size, bool isPlatform);
	void AddBattery(const glm::vec2& position);
	void AddPlayer();
	void AddDoor(const std::function<void()>& onLeave);

	void Collect(const arche::GameObject* pObject);

	arche::Scene* m_pScene{};
	PlatformerComponent* m_pPlayer{};
	InteractionComponent* m_pDoor{};
	TransitionComponent* m_pTransition{};
	int m_CollectedCount{};
};
