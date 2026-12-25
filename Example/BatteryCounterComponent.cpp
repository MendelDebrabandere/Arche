#include "BatteryCounterComponent.h"

#include <string>

#include "Tyche/Core/Timer.h"
#include "Tyche/Events/EventQueue.h"
#include "Tyche/Rendering/RenderOffset.h"
#include "BatteryComponent.h"
#include "Style.h"

using namespace tyche;

BatteryCounterComponent::BatteryCounterComponent()
{
	EventQueue::GetInstance().AddListener(this);
}

BatteryCounterComponent::~BatteryCounterComponent()
{
	EventQueue::GetInstance().RemoveListener(this);
}

void BatteryCounterComponent::Update()
{
	m_Hop.Update(Time::GetInstance().GetDelta());
}

void BatteryCounterComponent::Render() const
{
	const RenderOffset offset{ { 0.f, -m_Hop.Get() } };
	const std::string text{ "Batteries " + std::to_string(m_Count) + '/' + std::to_string(BatteryComponent::Total) };
	const auto pFont{ style::GetFont() };
	RenderPanel({ 8, 8, pFont->GetWidth(text) + 16, 19 }, style::Box);
	pFont->Render(text, { 16.f, 14.f }, style::Box.Text);
}

void BatteryCounterComponent::OnEvent(const Event& event)
{
	if (event.name != BatteryComponent::CollectedEvent) return;

	++m_Count;
	m_Hop.Start(0.f, 6.f, 0.3f, Ease::Hop);
}
