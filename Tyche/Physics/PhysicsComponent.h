#pragma once
#include "Tyche/Scene/Component.h"

namespace tyche
{
	struct CollisionState
	{
		bool BottomCollision{};
		bool TopCollision{};
		bool RightCollision{};
		bool LeftCollision{};
	};

	class PhysicsComponent final : public tyche::Component
	{
	public:
		void FixedUpdate() override;
		void DescribeProperties(PropertyList& properties) override;

		void SetPhysicsSettings(bool gravity, bool collision, bool isStatic);
		void Jump(float speed);
		void SetPlatform(bool val) { m_Platform = val; }

		CollisionState GetCollisionState() const { return m_CollisionState; }
		void SetGrounded(bool val); // lets an object jump while it is not standing on a floor

	private:
		static const PhysicsComponent* FindSolid(const GameObject* pObject);

		void DoCollisionLogic();
		void DoGravityLogic();

		bool m_Gravity{ true };
		bool m_Collision{ true };
		bool m_Static{ false };

		CollisionState m_CollisionState{};

		float m_VerticalSpeed{};
		float m_GravityAccel{ 500 };
		float m_MaxFallSpeed{ 1000 };

		bool m_Platform{ false };
	};
}

