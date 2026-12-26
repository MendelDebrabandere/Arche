# How Tyche works

This page explains the main patterns in the engine and why they are there. Most of them come from [Game Programming Patterns](https://gameprogrammingpatterns.com) by Robert Nystrom.

## One frame
`Tyche::Run` in [`Tyche.cpp`](../Tyche/Tyche.cpp) is the game loop. Every frame goes through the same steps:

```mermaid
flowchart LR
    Time[Measure time] --> Input[Input runs commands]
    Input --> Fixed["Fixed update, 0 or more times"]
    Fixed --> Update
    Update --> Events[Send queued events]
    Events --> Cleanup[Remove destroyed objects]
    Cleanup --> Render
    Render --> Time
```

**Physics has a fixed time step** of 5 milliseconds. A fast computer and a slow one then calculate the same jump. The loop saves up the time that passed and spends it in equal steps, so a frame can have several fixed updates or none. Everything else, such as animation and walking, uses the real length of the frame.

A frame never counts as longer than 50 milliseconds. Otherwise, dragging the window would make everything jump ahead afterwards. A paused game has frames of 0 milliseconds: it still draws and reads input, but nothing that depends on time moves.

## Objects and components
A scene owns game objects, and a game object owns its components and its children, all with `std::unique_ptr`. There is one owner for everything, so nothing has to be deleted by hand. A raw pointer to an object or component only looks at it and never owns it.

**Components instead of inheritance.** A robot that walks, talks and has a reflection is an object with those components. With inheritance, every combination would need a class of its own. An object can have one component of each type, and adding a second one throws an error, because it is nearly always a mistake.

Components are updated and drawn in the order they were added. That is why a reflection is added before the sprite it belongs to: the sprite is then drawn on top.

**A handle knows when its object is gone.** An object that was destroyed leaves every raw pointer to it behind, and using one of those crashes, or worse, doesn't. Whoever keeps another object that can disappear first, uses a `GameObjectHandle`: it returns the object, or `nullptr` once it is destroyed. In a crowd, everyone keeps handles to the people they walk around, so those can leave at any time. A raw pointer is still fine for something that lives just as long, such as another component of the same object.

**Transforms are only calculated when needed.** A child stores its position relative to its parent. When something moves, it and its children are marked as changed, and the world position is calculated the next time someone asks for it (a dirty flag).

### Changing the scene while it updates
A component can create, destroy or move objects at any time, also while the scene is looping over them. Doing that directly would break the loop, so the scene waits:

| Change | When it happens |
| --- | --- |
| `CreateGameObject` | The object exists right away, and joins the scene after the current update |
| `SetParent` | After the current update |
| `Destroy` | The object stops updating and colliding right away, and is deleted at the end of the frame |
| `RemoveScene` | The scene is deleted at the same moment as the destroyed objects |

The scene tests check each of these, and the ASan configuration checks that no deleted memory is used.

## Scenes in files
A scene can be written in code, or in a text file that `LoadScene` reads. The file has the objects, their components and the values of those components, and [`SceneFile.h`](../Tyche/Scene/SceneFile.h) explains how it looks. `SaveScene` writes the same file again.

Two small things make that work:
- **`DescribeProperties`**: a component lists what can be changed about it, each with a name. Loading, saving and the editor all use that same list, so nothing has to be written twice.
- **`ComponentRegistry`**: knows which component belongs to the name in the file. This is the Factory Method pattern. A game registers its own components, and then they work like those of the engine.

What an object does with others, such as who follows whom, stays in code. The code finds an object from the file by its name with `Scene::Find`. In the example, [`garden.scene`](../Example/Data/garden.scene) has everyone and everything as it is when the game starts, and `Garden.cpp` gives them something to do.

## Collisions
Finding what touches takes two steps, as in most engines. The **broad phase** quickly finds what is close, and the **narrow phase** calculates exactly how far two boxes overlap.

The broad phase is a `CollisionGrid`: the world is divided into square cells of 64 pixels, and every collider is listed in the cells it touches. It only has to look at the others in its own cells, instead of at the whole scene. The cells are in a hash map, so the world has no edges and empty places cost nothing. A tree of boxes, which Box2D uses, handles very different sizes better, but it is a lot more code. In a 2D game most things are about the same size, and the few huge ones are kept in a list of their own.

With 1000 moving objects, a fixed update takes about 3 milliseconds with the grid, and took 106 without it.

- **Every collider has layers**, and says which layers it collides with. Both have to agree, so a coin can ignore other coins.
- **Colliders of children count**, and belong to the object at the top. A crate can have several boxes, which never collide with each other.
- **The order is always the same**: whoever was added first is handled first. The order of a hash map would make a jump end differently from one time to the next.

### Tile maps
A tile map is one component instead of an object for each tile, so a level of a million tiles is only a list of numbers. It draws just the tiles that are on the screen. For the physics, it joins the solid tiles that touch each other into boxes that are as large as possible. That keeps the number of colliders low, and nobody trips over the edge between two tiles of the same floor.

## Talking to each other without knowing each other
There are three ways to send a message, from close to far apart:

- **A function** (`std::function`) when there is one listener. A collider calls one when something overlaps it.
- **Subject and observer** when several objects want to know about one specific object, right away.
- **The event queue** when the sender doesn't care who listens. Events wait until the end of the update, so a listener never runs in the middle of someone else's work. In the example, a battery sends an event when it is collected. The counter on the screen and Fern's memory both hear it, even though Fern is in a scene that isn't active.

Listeners can add or remove listeners while they handle an event.

**Input uses commands.** A key is bound to an object with an `Execute` function, so the input code knows nothing about the game, and another place can bind other commands to the same keys. A command can even remove all bindings, including its own. It is kept alive until the next frame so that it can finish. A controller works the same way, and its commands belong to a button instead of a device, so it doesn't matter which controller it is or when it is connected. It only rumbles while the player uses it, so one that lies on the table stays quiet.

## Services
`Renderer`, `ResourceManager`, `InputManager`, `SceneManager`, `EventQueue` and `Time` are singletons. There is one window and one game loop, and nearly every component needs one of them. The price is that dependencies are not visible in a constructor, and that tests share them, so the tests empty them after each test.

**Sound goes through a service locator** instead, because it has more than one version. Without a sound system, the locator returns one that does nothing, so a game never has to check if there is sound. `SDLSoundSystem` loads and starts sounds on its own thread, because loading a file would hold up a frame. The game only puts a request in a queue. Short sounds are decoded once and stay in memory. Music and ambience are long, so they stay compressed and are decoded while they play. Every sound belongs to a group, such as music or voices, because that is what a player wants to set the volume of.

**A sound can have a place.** `Hear` turns a position in the world into how much it comes from the left or the right, and how loud it is from there. `SoundDetails` takes that along, together with a pitch: footsteps that are all a little higher or lower don't sound like a machine. A sound with another pitch is decoded again, at another speed. `MuffleFilter` takes the high tones away from a muffled loop. It only works on a list of numbers, so the tests can check it without any sound.

**Resources are shared.** The resource manager keeps one copy of each texture and font. Components hold a `std::shared_ptr`, and at the end of each frame the manager lets go of everything that nobody else holds.

## Changes while the game is running
A `FileWatcher` says which files in the data folder were saved. It looks at their times a few times per second, which costs next to nothing and works everywhere. What to do with a change is up to the game. `ResourceManager::Reload` puts the new picture inside the `Texture2D` that everyone already shares, so nobody has to know about it. `DialogueComponent::ReplaceScript` looks up the current step in the new script, and goes on from there. Both leave everything as it was when there is a mistake in the file. The example does this in `LiveReloadComponent`.

## Drawing
**SDL stays inside the engine.** A game only sees Tyche's own types, such as `Color`, `Rect`, `Key` and `Button`, and it never includes an SDL header. SDL is only used in the source files that talk to the computer: the renderer, textures, fonts, input, sound and `Platform`. Moving to another version or library then changes those files, and not every game.

The game draws at its own resolution, such as 480 by 270. SDL shows that a whole number of times larger, so that every pixel stays a square of the same size. The camera is rounded to whole pixels too, separately from the objects. Without that, objects next to each other would shake while the camera moves.

Root objects are sorted by layer. In the `World` layer, whoever is lower on the screen is closer, and is drawn in front. The `Interface` layer ignores the camera. A scroll factor makes a layer of hills move slower than the ground in front of it.

**The camera zooms with a picture of the world.** While it is zoomed in or shakes, the world is drawn into a texture first, and that texture is shown a bit larger. No object has to know about it, and there are never gaps between tiles. It can't zoom out, because the texture is only as large as the screen. Otherwise the world is drawn on the screen directly.

When the camera follows someone smoothly, it is always a whole number of pixels behind. Otherwise the camera and whoever it follows would move to their next pixel at different moments, and that looks like shaking.

**Menus move with tweens.** A `Tween` is a number on its way to another number, such as the position of a card that slides in. An `Ease` says how it gets there: slowly at the end, a little too far and back, or bouncing. It isn't a component and doesn't know what it moves, so anything can have one, or five. A list uses one tween with a delay for each row. For players who don't want movement, one switch puts every tween at its end right away.

**A wipe is one grey picture.** While a `FadeComponent` with a pattern closes, every pixel of the picture that is darker than some brightness is black on the screen, and that brightness goes up. The dark parts close first. So a new shape for the change between two places is only a new picture, such as the drop in the example, and the engine doesn't have to know any shapes.

**Light is a second picture.** When a scene has a dark ambient light, everything is drawn as usual first. Then a light map of the same size starts out black. Everything draws itself there once more, in the same order: black, or as bright as its own light. After that, every `LightComponent` adds a soft round light, and the ambient light comes on top everywhere. The world is multiplied by the light map, so it stays as it was drawn under a lamp and turns dark further away. The interface comes after that, so it is always readable.

- **It needs no shaders**, only two ways of blending that SDL has on every computer, also without a graphics card. That is why the tests can check the light too. Shaders become worth it for light that falls on a surface from one side, or for shadows with soft edges.
- **Any component can give light** by overriding `RenderLight`. `RenderOwnLight` is for how bright something itself stays: with its own light, the bright windows of a house stay bright and its dark walls don't, without a second picture for it. Whoever walks past covers that light, because otherwise the windows would shine through them.
- **A lamp can have shadows.** It asks the collision grid which boxes near it block light, and draws a black shape behind each side that faces away from the lamp. That happens on a texture for this lamp alone, so its shadows never take away the light of another lamp.
- **The light can't be brighter than white**, so lamps never make a picture brighter than it was drawn. The glow in the air around a lamp is drawn into the world itself.
- **A scene without a dark ambient light skips all of this.**

`RainComponent` is an object pool: a drop that is done splashing falls again from the top, so rain never allocates memory after it starts.

## The editor
The editor is a program next to the game. Both use the same library with the code of the game, and only the editor also has [Dear ImGui](https://github.com/ocornut/imgui), which draws the panels.

**The game draws on a texture instead of on the window.** The renderer has one place where everything ends up, and for the editor that is a texture on the graphics card. The game doesn't notice. The panels use the same connection to the graphics card, so the texture is shown without copying it. A finished game still draws on its window directly.

**The panels are made again every frame.** That is how an immediate mode interface works: `if (ImGui::Button("Play"))` draws a button and says whether it was clicked. No button has to be kept or updated, so a panel always shows what is there right now.

**There is only a game during Play.** The editor opens a scene file by itself, without the game around it. Play makes the game, and a function that the game gives to the editor says how. Stop throws it away with everything that happened in it, so nothing can be left behind, and no component has to know how to undo itself. When the game makes a mistake, the editor stops it and shows the error, and nothing that wasn't saved is lost.

**Editing has its own camera.** Before Play, the picture is as large as the panel and shows any part of the place, also outside of what the player can see. Parallax is off then, so everything is where its file puts it. With Play, the picture is what the player sees.

**The keyboard goes to one place.** The game only hears it while it plays and its panel is selected. Without that, typing a name in another panel would make someone walk.

**A change is a command.** Everything that someone does to a scene is an object that knows how to do it, and how to take it back. `EditHistory` keeps them in a row: undo goes one back, and redo goes one forward. This is the command pattern, the same as for the keys in `InputManager`. There are only two kinds. One changes a value, and because every property can be written as text, it works for a new component without any code. The other adds an object, and deleting is the same thing the other way around.

- **Dragging is one step.** While someone holds the mouse button, all changes of the same value become one command.
- **A command doesn't point to an object**, because Play, Stop and deleting make new ones. It has the number of the object in its file, and finds the new one with that. An object keeps its number while the editor is open, also when others before it are gone.

**The text of the file is what is being edited.** `SceneText` keeps the file as lines, and every command changes those. When a scene loads, for the editor or for the game, it is read from there instead of from the disk, so what isn't saved is there too. After adding or deleting something, the scene simply loads again. Saving writes the lines to the disk. Nobody touched the others, so the comments and the order of everything stay as someone wrote them, and undoing everything gives back exactly the same file.

**No panel knows a component by name.** The Details panel shows what `DescribeProperties` lists, and picks a field by the type of each value. A component of a game shows up there by itself once it is in the `ComponentRegistry`.

**Every kind of file has its own `Document`.** The Content Browser gives a file to `DocumentTabs`, which makes the document that fits: a picture, a sound or text. A new kind of file only needs one more class. After saving, a file goes the same way as one that another program changed: the `FileWatcher` sees it, and the level, the thumbnails and the other tabs read it again. That is also why a text file that changed somewhere else is never written over.

**The story editor works in the same way.** `DialogueText` keeps a story file as lines, just like `SceneText`, and knows what each line means because `DialogueScript` reads them. `StoryEditor` has all the files, which line is selected and its own `EditHistory`, but doesn't draw anything. The two panels only show it and tell it what someone did, so they never have to know about each other: a click on a block selects a section, and the script shows whatever is selected. `StoryGraph` finds a place for the blocks by itself. The further a section is from the start, the further it is to the right.

**What only exists during the game isn't in the way.** Rain, text boxes and fades are made by code, so they aren't there while someone edits. A scene file is the beginning of a place, and everything that changes later is up to the game. When something happens later at a certain spot, the scene has a marker there: an object with a name and a position, and nothing to see. The code finds it by its name, and the editor draws it, so the spot can be moved without touching the code. In the garden, `machine_side` is where Fern walks to start the machine.

## Dialogue
A conversation goes through four classes, and each of them has one job:

```mermaid
flowchart LR
    File[Text files] --> Script[DialogueScript<br>reads and checks]
    Script --> Component[DialogueComponent<br>plays]
    Memory[DialogueMemory<br>what happened before] <--> Component
    Component --> Box[DialogueBoxComponent<br>shows]
```

- **The story is data.** Someone can write a conversation without touching C++, and the game adds its own commands, such as `@rain` in the example.
- **A mistake is found at the start.** A missing section, an unknown speaker or a condition that isn't complete throws an error with the file and line, before anyone has to play up to that point.
- **A step is a `std::variant`** of a line, choices, a command or a jump. `std::visit` doesn't compile when one of them isn't handled.
- **A command returns a condition** when it takes time. `@walk machine` returns "has she arrived?", and the conversation waits for it. This makes small cutscenes possible without threads or coroutines.
- **`DialogueComponent` keeps the last lines and answers**, each with what the speaker was called at that moment. The game decides how to show them.
- **A stranger is a speaker with a description instead of a name**, until the memory has a certain fact.
- **Tags in the text**, such as `{happy Listen!}`, name a style that the game chose. The text says what a word means, and the game decides whether it shakes, waves or changes color. The tags are checked at the start too.
- **What is said is separate from how it looks**, so the tests can play a conversation without drawing anything.

## Tests
[`Tests`](../Tests) has a framework of one header, so that the engine needs no extra library. The tests use SDL's dummy video driver and software renderer, so they need no window or graphics card. They still draw for real: the tests for layers, fades and reflections read back the pixels. `Time::Advance` sets the length of a frame, which makes every run the same.

A controller is simulated by SDL. The sound thread, the game loop itself and the panels of the editor have no automatic tests.

## Limits, and ideas for later
- **Shadows have hard edges**, and only boxes cast them.
- **Colliders are boxes**, without rotation, and a moving object is only pushed back by its own collider. Those of its children only report what they touch.
- **A conversation can be interrupted once.** A second interruption replaces the first one instead of coming back to it.
- **Reflections ignore the scale of a sprite.**
- **The dialogue box has a fixed layout** that suits a width of about 480 pixels.
- **Windows only**, because the build uses Visual Studio projects.
