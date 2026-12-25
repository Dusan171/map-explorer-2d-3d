# Interactive 2D/3D Map Explorer

Two desktop applications written in C++ and OpenGL that let you explore a city map and measure distances on it. The 2D and 3D versions share the same idea, but each has its own renderer.

Both have two modes:

- **Walking:** move across the map while the app tracks the distance traveled.
- **Measuring:** place points on the map and read the total length of the path between them.

## Screenshots

| | Walking | Measuring |
|---|---|---|
| **3D** | ![3D walking mode: a humanoid player on the map seen from an angled camera](3DHod.png) | ![3D measuring mode: two red pins connected by a line on the map](3DMerenje.png) |
| **2D** | ![2D walking mode: a pin marking the player at the center of the map](2dHod.png) | ![2D measuring mode: two points connected by a line on the full map](2dMerenje.png) |

## Features

| | 2D | 3D |
|---|---|---|
| **View** | Top-down; the map scrolls under a centered player | Angled perspective camera that follows the player |
| **Player** | Pin icon | Humanoid model built from transformed cubes |
| **Measuring** | Points connected by lines on the full map | 3D pins connected by lines, each pin casting a red glow |
| **Lighting** | None | Ambient and diffuse light, plus up to 20 pin lights with distance attenuation |

## Controls

| Input | Action |
|---|---|
| `W` `A` `S` `D` | Move the player (walking mode) |
| Arrow keys | Move the camera (3D only) |
| `R` or click the top-right icon | Switch between walking and measuring |
| Left click on the map | Add a point (measuring mode) |
| Left click on a point | Remove it (measuring mode) |
| `Esc` | Exit |

The number in the top-left corner is the distance walked or measured, in map units.

## Build and run

**Requirements:** Windows, a GPU with OpenGL 3.3 support, and Visual Studio 2022 with the *Desktop development with C++* workload.

1. Clone the repository:
   ```
   git clone https://github.com/Dusan171/map-explorer-2d-3d.git
   ```
2. Open one of the solutions in Visual Studio:
   - 2D: `2D/Kostur.sln`
   - 3D: `3D/Kostur/Kostur.sln`
3. Right-click the solution and choose **Restore NuGet Packages**.
4. Select the `x64` platform and press `Ctrl+F5`.

Both apps open in fullscreen. Shaders and images are loaded by relative path, so if you start the `.exe` directly, run it from the folder that contains the `.vcxproj` file.

## How it works

- **Mouse picking (3D):** a click is unprojected through the inverse view-projection matrix into a world-space ray, which is then intersected with the ground plane to find the point on the map.
- **Geometry (3D):** cylinder and sphere meshes are generated in code.
- **Resource management (3D):** `Mesh` owns its OpenGL buffers through RAII and is movable but not copyable. `Shader` owns its program and caches uniform locations.
- **Text:** all digits of a number are written to one buffer and drawn with a single draw call from a font texture.
- **Movement:** speed is independent of frame rate, and diagonal movement is normalized.

## Project structure

```
2D/
  Source/, Header/    Application (state, input, main loop), Renderer, Util
  Basic.vert/.frag    Shaders
3D/Kostur/
  Source/, Header/    Main (input, scene), Camera, Mesh, Shader, Renderer, Util
  Basic3D.vert/.frag  Scene shaders
  Basic.vert/.frag    HUD shaders
```

## Built with

C++, OpenGL 3.3, GLSL, [GLFW](https://www.glfw.org/), [GLEW](https://glew.sourceforge.net/), [GLM](https://github.com/g-truc/glm), [stb_image](https://github.com/nothings/stb)
