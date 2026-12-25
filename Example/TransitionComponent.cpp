#include "TransitionComponent.h"

#include <utility>

#include "Tyche/Effects/FadeComponent.h"
#include "Tyche/Scene/GameObject.h"

using namespace tyche;

void TransitionComponent::Initialize()
{
	m_pFade = m_pOwner->GetOrAddComponent<FadeComponent>();
	m_pFade->SetPattern("drop.png");
}

void TransitionComponent::Update()
{
	if (!m_OnDark || !m_pFade->IsDone()) return;

	// Empty it first, because the function can start another transition
	const auto onDark{ std::exchange(m_OnDark, nullptr) };
	onDark();
}

void TransitionComponent::Enter()
{
	m_pFade->FadeTo(1.f, 0.f);
	m_pFade->FadeTo(0.f, 0.5f);
}

void TransitionComponent::Leave(const std::function<void()>& onDark)
{
	m_pFade->FadeTo(1.f, 0.35f);
	m_OnDark = onDark;
}

bool TransitionComponent::IsBusy() const
{
	return !m_pFade->IsDone();
}
