#pragma once
#include <functional>

#include "Tyche/Scene/Component.h"

/**
 * Something the player can use from close by. It shows the key for that above its owner.
 */
class InteractionComponent final : public tyche::Component
{
public:
	// It can't be used while the player is busy with something else
	void Setup(const tyche::GameObject* pPlayer, float promptHeight, const std::function<bool()>& isBusy, const std::function<void()>& action);

	void Render() const override;

	// Does nothing when the player is too far away or busy
	void Interact() const;

private:
	bool CanInteract() const;

	const tyche::GameObject* m_pPlayer{};
	float m_PromptHeight{};
	std::function<bool()> m_IsBusy{};
	std::function<void()> m_Action{};
};
