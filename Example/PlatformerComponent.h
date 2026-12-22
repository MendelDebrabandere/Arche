#pragma once
#include "Arche/Scene/Component.h"

namespace arche
{
	class PhysicsComponent;
	class SpriteComponent;
}

/**
 * Runs and jumps, in a place seen from the side. Needs a sprite and physics on the same object.
 */
class PlatformerComponent final : public arche::Component
{
public:
	void Initialize() override;
	void Update() override;

	// Runs this way during the next update: 1 is right, and -1 is left
	void Run(float direction) { m_Input += direction; }
	// Only works while standing on something
	void Jump();

private:
	void Animate(bool isRunning);

	arche::PhysicsComponent* m_pPhysics{};
	arche::SpriteComponent* m_pSprite{};

	float m_Input{};
	bool m_IsFacingLeft{};
	bool m_IsRunning{};
};
