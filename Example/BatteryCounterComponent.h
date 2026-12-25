#pragma once
#include "Tyche/Core/Tween.h"
#include "Tyche/Events/EventListener.h"
#include "Tyche/Scene/Component.h"

/**
 * Shows how many batteries were collected, and hops when there is another one
 */
class BatteryCounterComponent final : public tyche::Component, public tyche::EventListener
{
public:
	BatteryCounterComponent();
	~BatteryCounterComponent() override;

	void Update() override;
	void Render() const override;
	void OnEvent(const tyche::Event& event) override;

private:
	int m_Count{};
	tyche::Tween m_Hop{};
};
