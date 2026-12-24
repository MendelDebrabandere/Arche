arche_add_program(Tests
	CameraTests.cpp
	CoreTests.cpp
	DialogueTests.cpp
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
	TileMapTests.cpp
	TweenTests.cpp
)

add_test(NAME Tests COMMAND Tests)
