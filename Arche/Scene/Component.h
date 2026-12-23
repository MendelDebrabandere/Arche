#pragma once

namespace arche
{
	class Transform;
	class GameObject;
	class PropertyList;

	class Component
	{
	public:
		Component() = default;
		virtual ~Component() = default;

		Component(const Component& other) = delete;
		Component(Component&& other) = delete;
		Component& operator=(const Component& other) = delete;
		Component& operator=(Component&& other) = delete;

		virtual void Initialize() {}
		virtual void Render() const {}
		// Draws how much light this gives, when its scene is dark
		virtual void RenderLight() const {}
		virtual void FixedUpdate() {}
		virtual void Update() {}

		// Lists what a scene file can change about this
		virtual void DescribeProperties(PropertyList& /*properties*/) {}

		GameObject* GetOwner() const;
		void SetOwner(GameObject* pParent);

	protected:
		GameObject* m_pOwner{};
	};
}