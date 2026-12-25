#include "Arche/Scene/ComponentRegistry.h"

#include <stdexcept>

#include "Arche/Effects/LightComponent.h"
#include "Arche/Effects/ParticleComponent.h"
#include "Arche/Effects/ReflectionComponent.h"
#include "Arche/Effects/ShadowComponent.h"
#include "Arche/Physics/ColliderComponent.h"
#include "Arche/Physics/PhysicsComponent.h"
#include "Arche/Rendering/SpriteComponent.h"
#include "Arche/Rendering/TextureComponent.h"
#include "Arche/Rendering/TileMapComponent.h"
#include "Arche/Scene/CameraComponent.h"

using namespace arche;

ComponentRegistry::ComponentRegistry()
{
	Register<CameraComponent>("Camera");
	Register<ColliderComponent>("Collider");
	Register<LightComponent>("Light");
	Register<ParticleComponent>("Particles");
	Register<PhysicsComponent>("Physics");
	Register<ReflectionComponent>("Reflection");
	Register<ShadowComponent>("Shadow");
	Register<SpriteComponent>("Sprite");
	Register<TextureComponent>("Texture");
	Register<TileMapComponent>("TileMap");
}

Component* ComponentRegistry::Add(GameObject& object, const std::string& name) const
{
	const auto it{ m_Creators.find(name) };
	if (it == m_Creators.end())
		throw std::runtime_error("there is no component called " + name);

	return it->second(object);
}

const std::string& ComponentRegistry::GetName(const Component& component) const
{
	const auto it{ m_Names.find(typeid(component)) };
	if (it == m_Names.end())
		throw std::runtime_error(std::string{ typeid(component).name() } + " has no name in the ComponentRegistry");

	return it->second;
}

std::string ComponentRegistry::FindName(const Component& component) const
{
	const auto it{ m_Names.find(typeid(component)) };
	return it == m_Names.end() ? "" : it->second;
}
