#pragma once
#include <functional>

#include "Tyche/Scene/Component.h"

namespace tyche
{
	class FadeComponent;
}

/**
 * Hides the change from one place to another behind a black screen, which closes and opens like a drop
 */
class TransitionComponent final : public tyche::Component
{
public:
	void Initialize() override;
	void Update() override;

	void Enter();
	// Calls the function once nothing is visible anymore
	void Leave(const std::function<void()>& onDark);

	bool IsBusy() const;

private:
	tyche::FadeComponent* m_pFade{};
	std::function<void()> m_OnDark{};
};
