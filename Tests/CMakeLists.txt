tyche_add_program(Tests
	CameraTests.cpp
	CoreTests.cpp
	DialogueTests.cpp
	EditorTests.cpp
	EventTests.cpp
	InputTests.cpp
	Main.cpp
	MovementTests.cpp
	ParticleTests.cpp
	PhysicsTests.cpp
	RenderingTests.cpp
	SceneFileTests.cpp
	SceneTests.cpp
	SoundTests.cpp
	StoryTests.cpp
	TileMapTests.cpp
	TweenTests.cpp
)
target_link_libraries(Tests PRIVATE Tyche::Editor)

add_test(NAME Tests COMMAND Tests)
