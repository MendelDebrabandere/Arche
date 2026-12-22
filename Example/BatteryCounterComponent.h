#pragma once
#include "Arche/Events/EventListener.h"
#include "Arche/Scene/Component.h"

/**
 * Shows how many batteries were collected
 */
class BatteryCounterComponent final : public arche::Component, public arche::EventListener
{
public:
	BatteryCounterComponent();
	~BatteryCounterComponent() override;

	void Render() const override;
	void OnEvent(const arche::Event& event) override;

private:
	int m_Count{};
};
