#pragma once
#include "Arche/Scene/Component.h"

/**
 * A battery that floats in the air, and then above the head of whoever collects it.
 * Collecting it sends the event below, so that everyone who counts batteries can hear about it.
 */
class BatteryComponent final : public arche::Component
{
public:
	static constexpr const char* CollectedEvent{ "BatteryCollected" };
	static constexpr int Total{ 3 };

	void Update() override;

	void Collect(arche::GameObject* pCollector, int slot);

private:
	int m_Slot{};
};
