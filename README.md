# Engine_VAT

3D game engine built with **DirectX 12**, developed step by step as part of the master's practical exercises. Each exercise builds on the previous one, and the ones that produce visible output are marked with a Git tag. The goal and design decisions of every exercise are documented in [EXERCISES.md](https://github.com/VictorAnTe/Engine/blob/main/Exercises.md).

- **Author:** Víctor Andújar Terrón
- **Repository:** https://github.com/VictorAnTe/Engine

## Assignment 1: textured quad viewer

The current version (`v1.0`) shows a textured quad centred on the origin, together with a floor grid and the XYZ axes, a Unity-like editor camera and an ImGui window to change how the texture is sampled.

### How to run

- **Release build:** run `EngineVAT.exe`. With no arguments it starts the assignment scene (`Exercise5`) together with the editor. The `.exe` must stay next to the `.cso` shader files and the `Assets` folder. It needs the Microsoft Visual C++ Redistributable (x64), which is installed with Visual Studio and is also available from Microsoft.
- **From Visual Studio 2022:** open `Engine/Source/Engine.sln`, select `x64` and press F5. The working directory is already set to the `Game` folder in the project, and the scene is chosen with **Command Arguments**: set `Exercise5 Editor` to run the assignment scene. With no arguments, the latest exercise starts. Any other exercise runs with its name as argument (for example `Exercise4 Editor`).

### Camera controls

| Input | Action |
|---|---|
| Right mouse button + mouse | Free look around (FPS-like) |
| Right mouse button + `W` `A` `S` `D` | Move forward, left, backward and right |
| `Shift` (while moving) | Double movement speed |
| Mouse wheel | Zoom in and out |
| `Alt` + left mouse button + mouse | Orbit around the point the camera looks at |
| `F` | Focus the camera on the geometry |

The camera ignores the mouse and the keyboard while ImGui is using them (for example, when the cursor is over an editor window).

### Texture Viewer window

- Current **FPS** and average frame time.
- **Show grid** and **Show axis** checkboxes.
- **Sampler** combo: *Wrap + Bilinear*, *Clamp + Bilinear*, *Wrap + Point* and *Clamp + Point*. "Bilinear" uses `MIN_MAG_MIP_LINEAR`, so it also blends between mipmap levels; "Point" uses `MIN_MAG_MIP_POINT`.
- **Texture properties:** file, size and number of mip levels.

The texture is `Assets/Textures/dog.dds` (1080 x 1066, 11 mip levels). DDS, TGA and WIC formats (PNG, JPG, BMP...) are supported, and mipmaps are generated when the file has only one level and is not block-compressed.

### Additional functionality

- **Editor toolset:** dockspace, main menu bar, console with every log message, Configuration window (FPS and frame time graphs, window options, hardware information) and About window.
- **Texture properties** in the Texture Viewer window.
- **Camera input is blocked while ImGui wants it**, so using the editor never moves the camera.
- **Earlier exercises** can still be run one by one with command-line arguments.

### Comments for the teacher

- **Exercise numbering:** the textures slides call this task "Exercise 4". In this repository it is **Exercise 5** (`ModuleExercise5`), because every slide deck is one number behind the repository.
- **Samplers use `D3D12_COMPARISON_FUNC_NONE`** instead of `D3D12_COMPARISON_FUNC_ALWAYS` (slide 66). With the current D3D12 runtime, `ALWAYS` on a non-comparison filter raises debug layer warning #1361 (`CREATE_SAMPLER_COMPARISON_FUNC_IGNORED`), and the info queue breaks on warnings, as set up in the D3D12 initialization slides. `NONE` is the value the API provides for samplers that do not compare, and the result is the same.
- **`UpdateSubresources` records `CopyTextureRegion` for textures**, one per subresource with its placed footprint, not `CopyBufferRegion` as slides 42, 70 and 76 say. As can be seen in its implementation in `d3dx12.h`, `CopyBufferRegion` is only used when the destination is a buffer.
- **The quad is centred on the origin**, as in the slides, so its lower half lies below the grid plane.
- **The camera uses absolute mouse coordinates**, so free look and orbit stop when the cursor reaches the edge of the screen.
- **The project uses the `v143` platform toolset** (Visual Studio 2022). It also builds in newer Visual Studio versions with the v143 build tools installed.

## License

Released under the MIT License. See [LICENSE](https://github.com/VictorAnTe/Engine/blob/main/LICENSE) (`LICENCE.md` in the release zip).

The base application framework was provided as course material. Third-party libraries keep their own licenses, collected in the [Licences](Licences) folder.