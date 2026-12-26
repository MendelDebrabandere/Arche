add_library(Tyche STATIC
	Tyche.cpp
	Core/FileWatcher.cpp
	Core/Platform.cpp
	Core/ResourceManager.cpp
	Core/ServiceLocator.cpp
	Core/TaskThread.cpp
	Core/Timer.cpp
	Core/Tween.cpp
	Dialogue/DialogueBoxComponent.cpp
	Dialogue/DialogueComponent.cpp
	Dialogue/DialogueMemory.cpp
	Dialogue/DialogueScript.cpp
	Dialogue/DialogueSpeaker.cpp
	Effects/EmoteComponent.cpp
	Effects/FadeComponent.cpp
	Effects/LightComponent.cpp
	Effects/ParticleComponent.cpp
	Effects/RainComponent.cpp
	Effects/ReflectionComponent.cpp
	Effects/ShadowComponent.cpp
	Events/EventQueue.cpp
	Input/GameController.cpp
	Input/InputManager.cpp
	Movement/CrowdWalkerComponent.cpp
	Movement/GlideComponent.cpp
	Movement/HopComponent.cpp
	Movement/SwingComponent.cpp
	Movement/WalkComponent.cpp
	Physics/ColliderComponent.cpp
	Physics/CollisionGrid.cpp
	Physics/PhysicsComponent.cpp
	Rendering/Panel.cpp
	Rendering/Renderer.cpp
	Rendering/SpriteComponent.cpp
	Rendering/Texture2D.cpp
	Rendering/TextureComponent.cpp
	Rendering/TileMapComponent.cpp
	Rendering/WipePattern.cpp
	Scene/Camera.cpp
	Scene/CameraComponent.cpp
	Scene/Component.cpp
	Scene/ComponentRegistry.cpp
	Scene/GameObject.cpp
	Scene/PropertyList.cpp
	Scene/Scene.cpp
	Scene/SceneFile.cpp
	Scene/SceneManager.cpp
	Scene/Transform.cpp
	Sound/Hearing.cpp
	Sound/MuffleFilter.cpp
	Sound/SDLSoundSystem.cpp
	Text/BitmapFont.cpp
	Text/Font.cpp
	Text/StyledText.cpp
	Text/TextComponent.cpp
)
add_library(Tyche::Tyche ALIAS Tyche)

tyche_set_options(Tyche)
target_compile_features(Tyche PUBLIC cxx_std_20)
target_include_directories(Tyche PUBLIC ${PROJECT_SOURCE_DIR}) # Every include starts with Tyche/
target_link_libraries(Tyche PUBLIC SDL3::SDL3 SDL3_image::SDL3_image SDL3_mixer::SDL3_mixer SDL3_ttf::SDL3_ttf glm)
