# Tyche

<img src="Docs/logo.png" width="128" alt="Two blue comets falling straight down, and an orange one that swerves">

Tyche is my own 2D game engine in C++20. It is small, clean, and built around the patterns from [Game Programming Patterns](https://gameprogrammingpatterns.com) by Robert Nystrom.

*Tyche (TIE-kee) is the Greek goddess of chance. The Roman poet Lucretius wrote that atoms fell in straight lines until one of them swerved a little, by chance, and that the whole world came out of that.*

![The example: walking through a garden, talking to a robot, collecting batteries in a cellar and making it rain](Docs/example.gif)

*The [example](Example) in this repository. Everything in it runs on the features below.*

![The editor: moving a tree, undoing that, moving the robot next to Fern, and pressing Play to talk](Docs/editor.gif)

*The same garden in the [editor](#making-an-editor-for-a-game).*

## What it does
- **Scenes** made of game objects, components and parent-child transforms
- **Scene files**: objects and their components in a readable text file, which can be loaded and saved, also with the components of your own game
- **Pixel art** that stays crisp: the game draws at its own low resolution, and the window shows it a whole number of times larger
- **Tile maps**: levels made of small tiles, from the free editor [Tiled](https://www.mapeditor.org) or any text editor, with walls and platforms that work right away
- **A camera** that follows an object smoothly, zooms in and shakes, layers that draw closer objects in front, and parallax scrolling
- **Sprites and text**: sprite animation, font files, and pixel fonts that measure their own letters
- **Lighting**: an ambient light that can slowly change, with lamps of any color that can glow, flicker and cast shadows, and pictures with bright parts that stay bright in the dark
- **Smooth animation**: any number can slide, pop, bounce or hop to another one, for menus, cards and whole pages. Characters can jump, and show an emote in a bubble that pops up. The choices in a conversation do this too, and its portraits breathe, hop, shake and make way for each other.
- **Live reload**: save a picture or a conversation while the game is running, and it shows the new version right away, without losing your place
- **Particles** for steam, sparks, confetti or falling leaves, which can glow in the dark
- **Effects**: rippling reflections in water and wet ground, shadows, rain, and screen fades that can close in any shape
- **Movement seen from above**: walking in four directions by input or to a position, sliding along obstacles, crowds that walk around whoever stands in their way, and a signal for every footstep
- **Physics seen from the side**: gravity, collisions with layers and a grid that only checks what is nearby, one-way platforms and overlap events, at a fixed time step
- **Dialogue** in plain text files, with portraits, expressions, choices, also ones that show but can't be picked, talking sounds and words that move or change color, a history to read back, and a memory that can be saved so that conversations depend on what happened before
- **Input** from the keyboard and any brand of controller through commands, also when it is connected later, the device that was used last to show the right buttons, and rumble
- **Events** through an event queue, subjects and observers
- **Sound** on its own thread, behind a service locator: sounds that play over each other, loops that fade into each other, and a volume each for music, ambience, effects and voices. A sound comes from where it is on the screen, can be a little higher or lower each time, and a loop can sound as if it is behind a wall
- **An editor**, still young: click an object, change its values or drag it, add, copy or delete it, drag in a picture, undo that, save it to the scene file, and play the game right there. It is a program of its own, so a finished game doesn't contain it
- **A story editor** in there: every conversation as blocks with arrows, and next to it the lines like a script. Rewrite them, pick a face or a style for some words, and play the game from that line
- **Options for players**: pausing by letting no time go by, full screen, how fast text appears, and text and menus without movement

[How it works](Docs/Architecture.md) explains the main patterns and why they are there, and what the engine doesn't do.

It uses SDL3 for the window, rendering, fonts and sound, plus glm, and [Dear ImGui](https://github.com/ocornut/imgui) and the font [Roboto](https://fonts.google.com/specimen/Roboto) for the editor. All of them are included in `3rdParty`, so there is nothing else to install.

## Building
You need Windows, and Visual Studio 2026 with the "Desktop development with C++" workload for its compiler.

In CLion:

1. Open the folder.
2. In Settings | Build, Execution, Deployment | CMake, turn on "Enable profile" for the preset `x64-debug`, and turn it off for the profile "Debug" that CLion makes by itself. You only do this once.
3. Pick `x64-debug` and `Example` at the top, and hit Run.

The x86 presets need a toolchain of their own. In Settings | Build, Execution, Deployment | Toolchains, copy "Visual Studio", name the copy `Visual Studio x86`, and set its architecture to `x86`. Then enable `x86-debug` and `x86-release` like the other one.

Visual Studio can open the same folder. From a command line, use the "x64 Native Tools Command Prompt" of Visual Studio:

```
cmake --workflow --preset x64-release
```

The project has these parts, each with its own `CMakeLists.txt`:

| Target | What it is |
| --- | --- |
| `Tyche` | The engine, a static library |
| `Example` | A small game that shows what the engine can do |
| `TycheEditor` | The editor, a library that only editor programs use |
| `ExampleEditor` | The editor with the example in it |
| `Tests` | Automatic tests for the engine. They run without a window, and end with an error when something is broken. |

| Preset | Use it for |
| --- | --- |
| `x64-debug`, `x86-debug` | Everyday work. No optimizations, with all debug checks on. |
| `x64-asan` | Finding invalid memory use, such as reading an object after it is deleted. Needs the "C++ AddressSanitizer" component in Visual Studio. |
| `x64-release`, `x86-release` | Playing and sharing. |

A workflow, such as the command above, also runs the tests. Start `Tests.exe` with some text to only run the tests with that text in their name:

```
x64\Debug\Tests\Tests.exe dialogue
```

GitHub builds every preset and runs the tests in each of them on every push.

## The example
Fern's garden is dry, and the rain machine has no batteries. The example is a few minutes long and has two places:

- **The garden** is seen from above. It has a camera that zooms and shakes when the machine starts, layers, parallax, walking, a crowd of ladybugs, reflections, the dialogue, the rain and the steam. See [`garden.scene`](Example/Data/garden.scene) for everything in it, [`Garden.cpp`](Example/Garden.cpp) for what everyone does, and [`garden.txt`](Example/Data/garden.txt) for the conversation.
- **The cellar** is dark, and seen from the side. It has a tile map for the walls, lights with shadows that move along with the robot and the batteries, sparks, physics, platforms, overlap events, and batteries that become children of whoever collects them. See [`cellar.scene`](Example/Data/cellar.scene) and [`cellar.csv`](Example/Data/cellar.csv) for everything in it, and [`Cellar.cpp`](Example/Cellar.cpp) for what happens there.

Walk with the arrow keys or WASD, jump with up or space, and use things with E. F11 switches to full screen, and Escape ends it. The graphics were made for this example.

## Using it in a game
1. Add this repository to your game's repository as a submodule named `Tyche`.
2. In your `CMakeLists.txt`, add the engine and make your program with it. That sets the include folders, the warnings and the libraries, and puts the DLLs next to the program:

   ```cmake
   add_subdirectory(Tyche)
   tyche_add_program(MyGame Main.cpp)
   ```

3. Copy [`CMakePresets.json`](CMakePresets.json) from this repository, without the test steps.
4. Create the engine and run it:

```cpp
#include "Tyche/Tyche.h"
#include "Tyche/Core/ServiceLocator.h"

ServiceLocator::InitDefault();

Tyche engine{ "../Data/", "My game", { 480, 270 } }; // the resolution the game draws at
// Create your first scene here
engine.Run();
```

The [example](Example) shows the rest: `Main.cpp` is all it takes to start.

## Where things are
Every include starts with `Tyche/`, so a game always shows what it takes from the engine.

| Folder | What is in it |
| --- | --- |
| `Core` | Time, smooth animation, loading resources, noticing changed files, and finding services |
| `Scene` | Scenes, game objects, components and the camera |
| `Rendering`, `Text`, `Effects` | Textures and sprites, fonts, and light, fades, shadows, reflections and rain |
| `Movement`, `Physics` | Walking and gliding seen from above, and gravity and collisions seen from the side |
| `Dialogue` | Conversations from text files |
| `Input`, `Events`, `Sound` | Commands, the event queue and observers, and the sound thread |

## Making an editor for a game
The editor needs the code of the game too, because that has its components. So put everything except `main` in a library, and make two programs with it: one that plays the game, and one that edits it.

```cmake
set(TYCHE_EDITOR ON) # Before add_subdirectory(Tyche)

add_library(MyGame STATIC ...)
tyche_set_options(MyGame)
target_link_libraries(MyGame PUBLIC Tyche::Tyche)

tyche_add_program(MyGameEditor EditorMain.cpp)
target_link_libraries(MyGameEditor PRIVATE MyGame Tyche::Editor)
```

The start of the game goes in a class that inherits from `tyche::Game`, so that the editor can make a new one each time someone presses Play. See [`ExampleGame.h`](Example/ExampleGame.h) and [`EditorMain.cpp`](Example/EditorMain.cpp).

A game with conversations can also give its text files to `AddStory`. Then there is a button to write them, and the game says how to start in the middle of one.

Give the editor the `Data` folder of the source code instead of a copy next to the program, because it saves the scene files there.

| Keys | What it does |
| --- | --- |
| Click | Select an object |
| Drag | Move the selected object, or only in one direction with an arrow |
| Right mouse button | Look around |
| Mouse wheel | Zoom |
| Home | Show the whole place |
| Q, W | The tool to select, and the one to select and move |
| F | Show the selected object |
| Ctrl+D, Delete | Copy or delete the selected object. The plus above the Viewport adds a new one. |
| Ctrl+Z, Ctrl+Y | Undo, redo |
| Ctrl+S | Save everything |
| Alt+P | Play, stop |

While editing, there is only what the scene file has, as it is when the game starts. During Play, the Outliner also shows what the game makes in code, in gray. The Content Browser has every file in the data folder: double-click a scene to open it, or drag an image into the Viewport to make an object of it. Images, sounds and text files open in a tab of their own, where text can also be changed. For what happens later at a certain spot, add a marker: a place with a name, which the code of the game can find.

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
The engine started as Minigin, my project for the Programming 4 course at DAE, with a partial remake of Bubble Bobble as the game. That version is finished: play it from the [v1.1 release](https://github.com/MendelDebrabandere/Tyche/releases/tag/v1.1), or read the code on the [Minigin-BubbleBobble branch](https://github.com/MendelDebrabandere/Tyche/tree/Minigin-BubbleBobble).
