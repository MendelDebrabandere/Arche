#pragma once
#include "Arche/Core/Tween.h"
#include "Arche/Events/EventListener.h"
#include "Arche/Scene/Component.h"

/**
 * Shows how many batteries were collected, and hops when there is another one
 */
class BatteryCounterComponent final : public arche::Component, public arche::EventListener
{
public:
	BatteryCounterComponent();
	~BatteryCounterComponent() override;

	void Update() override;
	void Render() const override;
	void OnEvent(const arche::Event& event) override;

private:
	int m_Count{};
	arche::Tween m_Hop{};
};
