#include "Tyche/Scene/ComponentRegistry.h"

#include <stdexcept>

#include "Tyche/Effects/LightComponent.h"
#include "Tyche/Effects/ParticleComponent.h"
#include "Tyche/Effects/RainComponent.h"
#include "Tyche/Effects/ReflectionComponent.h"
#include "Tyche/Effects/ShadowComponent.h"
#include "Tyche/Physics/ColliderComponent.h"
#include "Tyche/Physics/PhysicsComponent.h"
#include "Tyche/Rendering/SpriteComponent.h"
#include "Tyche/Rendering/TextureComponent.h"
#include "Tyche/Rendering/TileMapComponent.h"
#include "Tyche/Scene/CameraComponent.h"

using namespace tyche;

ComponentRegistry::ComponentRegistry()
{
	Register<CameraComponent>("Camera");
	Register<ColliderComponent>("Collider");
	Register<LightComponent>("Light");
	Register<ParticleComponent>("Particles");
	Register<PhysicsComponent>("Physics");
	Register<RainComponent>("Rain");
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
