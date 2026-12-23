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
		// These two are only for a dark scene. The first draws how bright this itself stays, in the same order as Render, so
		// black covers the light of what is behind it. The second adds the light that it gives to everything around it.
		virtual void RenderOwnLight() const {}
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