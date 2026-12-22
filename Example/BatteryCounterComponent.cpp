#include "BatteryCounterComponent.h"

#include <string>

#include "Arche/Events/EventQueue.h"
#include "BatteryComponent.h"
#include "Style.h"

using namespace arche;

BatteryCounterComponent::BatteryCounterComponent()
{
	EventQueue::GetInstance().AddListener(this);
}

BatteryCounterComponent::~BatteryCounterComponent()
{
	EventQueue::GetInstance().RemoveListener(this);
}

void BatteryCounterComponent::Render() const
{
	const std::string text{ "Batteries " + std::to_string(m_Count) + '/' + std::to_string(BatteryComponent::Total) };
	const auto pFont{ style::GetFont() };
	RenderPanel({ 8, 8, pFont->GetWidth(text) + 16, 19 }, style::Box);
	pFont->Render(text, { 16.f, 14.f }, style::Box.Text);
}

void BatteryCounterComponent::OnEvent(const Event& event)
{
	if (event.name == BatteryComponent::CollectedEvent)
		++m_Count;
}
