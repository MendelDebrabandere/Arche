#pragma once
#include <vector>

#include "Arche/Scene/Component.h"
#include "Arche/Scene/GameObjectHandle.h"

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
		// Walks to the right with 1, or to the left with -1
		void Setup(float left, float right, float direction);
		void AddToAvoid(GameObject* pObject) { m_ToAvoid.push_back(pObject); }
		// Only for an object that is still there. They forget a destroyed one by themselves.
		void RemoveToAvoid(const GameObject* pObject);

		void Initialize() override;
		void Update() override;

	private:
		// The height to walk at right now: around whoever is in the way, or else in their own lane
		float FindLane();

		WalkComponent* m_pWalk{};
		std::vector<GameObjectHandle> m_ToAvoid{};
		GameObjectHandle m_InTheWay{};
		float m_Side{}; // Where to go around it: 1 is below, and -1 is above

		float m_Left{};
		float m_Right{};
		float m_Direction{ 1.f };
		float m_LaneY{};
	};
}
