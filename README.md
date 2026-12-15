# Klang Engine

A 3D game engine and editor written in KeyLang, a programming language I'm also building.
Everything from the window and GPU renderer to the editor UI is written from scratch in KeyLang,
with a few small C libraries for file formats and fonts.

> **Early and in progress.** nothing is stable yet.

## What it looks like

The editor is a blank canvas. You build your workspace out of panels and route them together with cables.

- **Canvas: an open workspace you can zoom (scroll wheel) and move around (middle-drag), over a
  dark background with a soft glow in the accent color.
- **Panels: move, resize and layer freely. A panel hidden behind another shows a small tab above
  it so you can bring it back.
- **Scenes: a see-through scene graph along the bottom (toggled with the Scenes tab). Each scene
  has its own canvas, and cables between scenes show the game's flow, like Main Menu → Level 1.

## How it works

- **Keys** are the engine's game objects. A **Hierarchy** panel holds Keys and folders. Keys can
  be parented to each other, and folders only organize.
- **Routing:** an **Inspector** routes into a Hierarchy, and a Hierarchy routes into an **Editor**.
  Several Hierarchies can feed one Editor. Adding a Hierarchy brings its Inspector already routed.
- **Inspector:** shows the selected Key: its Transform (drag a number to change it, double-click to
  type one) and its components, one tab each.
- **Components:** each Key can have components, added from the Inspector's **+** tab (a searchable     list grouped by category). Each component gets its own tab next to Transform. Components are being added one at a time, starting with **Shape** (cube, sphere, plane, cylinder, capsule or cone, with a size).
  
## Under the hood

- **KeyLang** for everything, calling C directly where needed.
- **SDL3** for the window, input and GPU (SDL_GPU, Metal on macOS).
- **HLSL shaders**, compiled to SPIR-V and Metal by `shaders.sh`, so they can carry over to Windows.
- A flat UI renderer with see-through blending, a font atlas baked with stb_truetype, and 3D views
  drawn inside Editor panels.

## Building

Right now it builds on **macOS** (Apple Silicon).

You need:
- The **KeyLang** compiler (`key`). *KeyLang isn't publicly available yet.*
- **SDL3:** `brew install sdl3`
- **glslang** and **spirv-cross** for the shaders: `brew install glslang spirv-cross`

Then, from the project folder:

```sh
bash shaders.sh   # turns Shaders/*.hlsl into the .msl files the engine loads
key run           # builds and runs
```

## Controls

| Action | How |
|---|---|
| Zoom the canvas | Scroll wheel (around the mouse) |
| Move around the canvas | Middle-drag |
| Add panels, Keys, folders, scenes | Right-click |
| Rename a Key or folder | Double-click it (or right-click → Rename) |
| Change a number | Drag it left/right (Shift for fine), or double-click to type |
| Route panels | Drag from a panel's right diamond to another panel |
| Open the scene graph | The **Scenes** tab at the bottom |

## Project layout

| File | What it does |
|---|---|
| `Main.klang` | Starts everything and runs each frame |
| `Platform.klang` | The only file that talks to SDL3: window, input, GPU, drawing |
| `UI.klang` | The canvas, panels, menus, scenes, Hierarchy, Inspector and typing |
| `Keys.klang` | Keys and folders |
| `Components.klang` | The component catalog |
| `Font.klang`, `KlangFont.c` | Text, through stb_truetype |
| `Model.klang`, `KlangModel.c` | Models and pictures, through cgltf and stb_image |
| `KlangText.c` | Reads typed text from SDL |
| `Shaders/` | HLSL shaders (and what `shaders.sh` makes from them) |

## Credits

- [SDL3](https://libsdl.org): window, input and GPU
- [cgltf](https://github.com/jkuhlmann/cgltf): glTF model loading
- [stb_image and stb_truetype](https://github.com/nothings/stb): pictures and fonts
- [Inter](https://rsms.me/inter/): the UI font (SIL Open Font License)
- The Duck model is from Khronos's [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets)

## License

Source available under the [PolyForm Shield License 1.0.0][LICENSE]. 
You can use, change and share it, including in commercial games, but not to make a product that competes with Klang Engine.
