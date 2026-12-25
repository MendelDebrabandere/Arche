#include "Tyche/Physics/PhysicsComponent.h"

#include <algorithm>

#include "Tyche/Core/Timer.h"
#include "Tyche/Physics/ColliderComponent.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/PropertyList.h"

using namespace tyche;

void PhysicsComponent::FixedUpdate()
{
	//reset collision state
	m_CollisionState = CollisionState{};
	//do logic
	DoGravityLogic();
	DoCollisionLogic();
}

void PhysicsComponent::SetPhysicsSettings(bool gravity, bool collision, bool isStatic)
{
	m_Gravity = gravity;
	m_Collision = collision;
	m_Static = isStatic;
}

void PhysicsComponent::Jump(float speed)
{
	m_VerticalSpeed = speed;
}

void PhysicsComponent::SetGrounded(bool val)
{
	m_CollisionState.BottomCollision = val;
}

// Something is solid when it or one of its parents has physics with collision
const PhysicsComponent* PhysicsComponent::FindSolid(const GameObject* pObject)
{
	for (; pObject; pObject = pObject->GetParent())
	{
		if (const auto pPhysics{ pObject->GetComponent<PhysicsComponent>() })
			return pPhysics->m_Collision ? pPhysics : nullptr;
	}
	return nullptr;
}

void PhysicsComponent::DoCollisionLogic()
{
	if (m_Static) return;

	const auto pCollider{ m_pOwner->GetComponent<ColliderComponent>() };
	if (!pCollider) return;

	using Side = ColliderComponent::Side;
	const auto pTransform{ m_pOwner->GetTransform() };
	for (const ColliderComponent* pOther : pCollider->FindNearby())
	{
		if (!pCollider->CanTouch(pOther)) continue;

		const PhysicsComponent* pSolid{ FindSolid(pOther->GetOwner()) };
		const auto overlap{ pCollider->GetOverlap(pOther) };
		if (!pSolid || !overlap) continue;

		// Platforms only collide from the top
		if (pSolid->m_Platform && overlap->WayOut != Side::Bottom) continue;

		switch (overlap->WayOut)
		{
		case Side::Left:
			pTransform->Translate(overlap->Depth, 0.f);
			m_CollisionState.LeftCollision = true;
			break;
		case Side::Right:
			pTransform->Translate(-overlap->Depth, 0.f);
			m_CollisionState.RightCollision = true;
			break;
		case Side::Top:
			pTransform->Translate(0.f, overlap->Depth);
			m_CollisionState.TopCollision = true;
			m_VerticalSpeed = 0.f;
			break;
		case Side::Bottom:
			// Whoever is still going up doesn't land
			if (m_VerticalSpeed <= -1.f) break;
			pTransform->Translate(0.f, -overlap->Depth);
			m_CollisionState.BottomCollision = true;
			m_VerticalSpeed = 0.f;
			break;
		}
	}
}

void PhysicsComponent::DoGravityLogic()
{
	if (m_Gravity == false || m_Static == true)
		return;

	const float fixedTimeStep{ Time::GetInstance().GetFixedTimeStep() };

	m_VerticalSpeed += m_GravityAccel * fixedTimeStep;
	m_VerticalSpeed = std::min(m_MaxFallSpeed, m_VerticalSpeed);

	m_pOwner->GetTransform()->Translate(0, fixedTimeStep * m_VerticalSpeed);
}

void PhysicsComponent::DescribeProperties(PropertyList& properties)
{
	properties.Add("gravity", m_Gravity);
	properties.Add("collision", m_Collision);
	properties.Add("static", m_Static);
	properties.Add("platform", m_Platform);
}
