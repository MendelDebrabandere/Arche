#include "PlatformerComponent.h"

#include "Tyche/Core/Timer.h"
#include "Tyche/Physics/PhysicsComponent.h"
#include "Tyche/Rendering/SpriteComponent.h"
#include "Tyche/Scene/GameObject.h"

using namespace tyche;

void PlatformerComponent::Initialize()
{
	m_pPhysics = m_pOwner->GetComponent<PhysicsComponent>();
	m_pSprite = m_pOwner->GetComponent<SpriteComponent>();
	Animate(false);
}

void PlatformerComponent::Update()
{
	constexpr float speed{ 90.f };
	m_pOwner->GetTransform()->Translate(m_Input * speed * Time::GetInstance().GetDelta(), 0.f);

	const bool isRunning{ m_Input != 0.f };
	const bool isFacingLeft{ isRunning ? m_Input < 0.f : m_IsFacingLeft };
	if (isRunning != m_IsRunning || isFacingLeft != m_IsFacingLeft)
	{
		m_IsFacingLeft = isFacingLeft;
		Animate(isRunning);
	}
	m_Input = 0.f;
}

void PlatformerComponent::Jump()
{
	constexpr float jumpSpeed{ -260.f };
	if (m_pPhysics->GetCollisionState().BottomCollision)
		m_pPhysics->Jump(jumpSpeed);
}

void PlatformerComponent::Animate(bool isRunning)
{
	m_IsRunning = isRunning;

	constexpr int columns{ 4 };
	const int row{ m_IsFacingLeft ? 2 : 1 };
	m_pSprite->Play({ .Rows = 4, .Columns = columns, .FirstFrame = row * columns, .FrameCount = isRunning ? columns : 1, .FrameTime = 0.1f });
}
