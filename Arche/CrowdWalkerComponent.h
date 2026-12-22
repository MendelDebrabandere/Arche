#pragma once
#include <vector>

#include "Component.h"

namespace arche
{
	class WalkComponent;

	/**
	 * Someone in a crowd, who walks from one side of the world to the other and then starts again.
	 * They steer around anyone in their way, like water around a stone. Needs a WalkComponent on the same object.
	 */
	class CrowdWalkerComponent final : public Component
	{
	public:
		CrowdWalkerComponent() = default;
		~CrowdWalkerComponent() override = default;

		CrowdWalkerComponent(const CrowdWalkerComponent& other) = delete;
		CrowdWalkerComponent(CrowdWalkerComponent&& other) = delete;
		CrowdWalkerComponent& operator=(const CrowdWalkerComponent& other) = delete;
		CrowdWalkerComponent& operator=(CrowdWalkerComponent&& other) = delete;

		// Walks to the right with 1, or to the left with -1
		void Setup(float left, float right, float direction);
		void AddToAvoid(const GameObject* pObject) { m_pToAvoid.push_back(pObject); }

		void Initialize() override;
		void Update() override;

	private:
		// How much to move up or down to not walk into someone
		float GetSidestep() const;

		WalkComponent* m_pWalk{};
		std::vector<const GameObject*> m_pToAvoid{};

		float m_Left{};
		float m_Right{};
		float m_Direction{ 1.f };
		float m_LaneY{};
	};
}
