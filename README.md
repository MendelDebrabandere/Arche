# Arche

Arche is my own 2D game engine in C++20. It is small, clean, and built around the patterns from [Game Programming Patterns](https://gameprogrammingpatterns.com) by Robert Nystrom.

- Scenes made of game objects, components and parent-child transforms
- Rippling reflections in wet ground, shadows, and rain
- Characters that walk in four directions, by input or to a position, and slide along obstacles
- Crowds that walk around whoever stands in their way
- Dialogue with portraits, expressions and choices, written in plain text files
- A dialogue memory that can be saved, so that conversations depend on what happened before
- Screen fades
- Physics with gravity, collisions, platforms and overlap events
- Crisp pixel art: the game draws at its own low resolution, and the window shows it a whole number of times larger
- A camera that follows an object, layers that draw closer objects in front, and parallax scrolling
- Sprite animation, textures, and text from font files or pixel fonts
- Keyboard and controller input through commands, for any brand of controller, and the device that was used last to show the right buttons
- Events through an event queue, subjects and observers
- Overlapping sounds, loops that fade into each other, and a volume for music, ambience, effects and voices each. Sound runs on its own thread, behind a service locator.
- Talking sounds and footsteps that follow the text and the walking animation
- Fixed time step for physics, separate from rendering

It uses SDL2 for the window, rendering, fonts and sound, plus glm. All of them are included in `3rdParty`.

## Building
You need Windows and Visual Studio 2026 with the "Desktop development with C++" workload. Rider works too, as long as those build tools are installed.

Open `Arche.sln`, pick a configuration and build. The engine is a static library, so it needs a game to run.

| Configuration | Use it for |
| --- | --- |
| Debug | Everyday work. No optimizations, with all debug checks on. |
| ASan (x64) | Finding invalid memory use, such as reading an object after it is deleted. Needs the "C++ AddressSanitizer" component in Visual Studio. |
| Release | Playing and sharing. |

GitHub builds every configuration on each push to `main`.

## Using it in a game
1. Add this repository to your game's repository as a submodule named `Arche`.
2. Add `Arche/Arche/Arche.vcxproj` to your solution, and make your game project depend on it.
3. In your game project, import `Arche/sdl.props`, add the `Arche` folder to the include directories, and link `Arche.lib`. For an ASan configuration, import `Arche/asan.props` too.
4. Create the engine and run it:

```cpp
#include "Arche/Arche.h"
#include "Arche/Core/ServiceLocator.h"

ServiceLocator::InitDefault();

Arche engine{ "../Data/", "My game", { 480, 270 } }; // the resolution the game draws at
// Create your first scene here
engine.Run();
```

The Minigin-BubbleBobble branch below is a complete game to look at.

## Where things are
Every include starts with `Arche/`, so a game always shows what it takes from the engine.

| Folder | What is in it |
| --- | --- |
| `Core` | Time, loading resources, and finding services |
| `Scene` | Scenes, game objects, components and the camera |
| `Rendering`, `Text`, `Effects` | Textures and sprites, fonts, and fades, shadows, reflections and rain |
| `Movement`, `Physics` | Walking and gliding seen from above, and gravity and collisions seen from the side |
| `Dialogue` | Conversations from text files |
| `Input`, `Events`, `Sound` | Commands, the event queue and observers, and the sound thread |

## Writing dialogue
A conversation is a text file. The game adds its own speakers and commands, and the engine tells you which line is wrong if there is a mistake.

```
# greeting
@walk guard gate
GUARD (stern): Who goes there?
? [honest] A friend -> friend
? [lie] Nobody -> nobody

# friend
-> party if trust >= 3
GUARD: Then come in.

# party
GUARD: Everyone is waiting for you!
```

`DialogueComponent` plays the file and `DialogueBoxComponent` shows it. The full format is explained in `DialogueScript.h`.

## History
The engine started as Minigin, my project for the Programming 4 course at DAE, with a partial remake of Bubble Bobble as the game. That version is finished: play it from the [v1.1 release](https://github.com/MendelDebrabandere/Arche/releases/tag/v1.1), or read the code on the [Minigin-BubbleBobble branch](https://github.com/MendelDebrabandere/Arche/tree/Minigin-BubbleBobble).
