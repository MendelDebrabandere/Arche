#pragma once
#include <memory>

namespace tyche
{
	class GameObject;

	/**
	 * Remembers an object without owning it, and knows when it is gone.
	 * Use this instead of a raw pointer for another object that can be destroyed first.
	 */
	class GameObjectHandle final
	{
	public:
		GameObjectHandle() = default;
		GameObjectHandle(GameObject* pObject);

		// Returns nullptr once the object is destroyed. Ask again every frame, instead of keeping the pointer.
		GameObject* Get() const { return m_pObject.lock().get(); }

	private:
		std::weak_ptr<GameObject> m_pObject{};
	};
}
