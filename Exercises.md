# Engine_VAT exercises

Goal, how to run and design decisions of every exercise, in the order they were done. See the [README](README.md) for the current version.

## Exercise 0 goal: DirectX 12 initialization

Leave the engine with a DirectX 12 foundation ready for rendering in later exercises. Specifically:

- Create a module (`ModuleD3D12`) that **initializes and releases** the core D3D12 objects.
- Enable DirectX **debugging tools** (Debug Layer, Info Queue) to catch incorrect API usage during development.
- Select the **highest-performance GPU** reported by Windows and create the D3D12 **device**, the context from which almost every other D3D12 object will be created.
- Verify on shutdown that **no DirectX objects are leaked**.

### Design decisions

- **One private method per step** (`createFactory`, `createAdapter`, `createDevice`, `setupInfoQueue`) instead of a long `init()`.
- **`HRESULT` checked during initialization.** The course slides don't do it, but a silent failure during DirectX initialization is hard to trace. If any step fails, `init()` returns `false` and the application does not start.
- **`factory`, `adapter` and `device` are `ComPtr` class members**, not locals, so they live as long as the module. Only the adapter is needed to create the device; the factory is kept for later use. Members are declared in creation order so they are destroyed in reverse order.
- **`#if defined(_DEBUG)` inside the functions, not in the `.h`.** The class interface is identical in Debug and Release, and the conditional code lives in the **.cpp** file.
- **High-performance adapter preference.** `EnumAdapterByGpuPreference` with `DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE` returns the adapter Windows ranks highest.
- **Explicit release in `cleanUp()`**, in reverse creation order (`device`, `adapter`, `factory`). `ComPtr` would do it automatically, but this makes the order deterministic and guarantees everything is freed before `ReportLiveObjects`.
- **`ReportLiveObjects` after `delete app`.** Only then is the report reliable, since the modules and their `ComPtr`s have already been destroyed. The `ComPtr<IDXGIDebug>` is local to `wWinMain` and not owned by any module.

## Exercise 1 goal: command execution and clearing the screen

Record and execute a first GPU command to clear the window to red. Specifically:

- Create the **command objects**: command queue, command allocators and command list.
- Create a **swap chain** with its back buffers and an **RTV descriptor heap** with one render target view per back buffer.
- Synchronize CPU and GPU with a **fence**.
- Record and submit the frame: transition the back buffer, `ClearRenderTargetView`, transition back, execute and present.
- Handle **window resize** and wait for the GPU on **shutdown**.

### How to run

1. Set the **Working Directory** to the `Game` folder (*Project → Properties → Configuration Properties → Debugging*).
2. Set `Exercise1` as **Command Arguments**.

Without the argument the engine starts as in Exercise 0 and nothing is drawn.

### Design decisions

- **The exercise lives in its own module (`ModuleExercise1`)**, activated by command-line argument in `Application`. `ModuleD3D12` stays as infrastructure and exposes what the exercise needs through getters, so later exercises can add their own module without touching this one.
- **The window handle is passed to `ModuleD3D12` through its constructor**, as `ModuleInput` already does, since `Module::init()` takes no parameters.
- **`CreateCommandList1`** is used instead of `CreateCommandList`, as recommended in the slides: the list is born closed and the allocator is attached later with `Reset`.
- **Three back buffers (`FRAMES_IN_FLIGHT`)**, used consistently by the swap chain, the RTV heap, the allocators and the fence values.
- **One command allocator and one fence value per back buffer.** The CPU only waits if the GPU is still using the buffer it wants to reuse.
- **`postRender` stores the fence value using the index saved in `preRender`**, not a new call to `GetCurrentBackBufferIndex()`. After `Present` that index already points to the next buffer, so the fence value would be associated with the wrong buffer.
- **The command list is reset before the first barrier**, because the barrier is itself a recorded command.
- **`ResizeBuffers` instead of recreating the swap chain.** On `WM_SIZE` the GPU is awaited, the back buffer references are released, the buffers are resized and the RTVs are rewritten in the same heap slots. Zero-sized requests are ignored.
- **`waitForGPU()` at the start of `cleanUp()`**, so nothing is released while the GPU may still be using it. It is guarded in case `init()` failed halfway.
- **`HRESULT` is checked when creating objects**, as in Exercise 0. It is **not** checked in the per-frame functions (`preRender`, `postRender`, `resize`, `waitForFence`), because `Module`'s virtual methods return `void` and there is no way to report the error. The debug layer catches these failures during development.

## Exercise 2 goal: resource creation (buffers)

Create the GPU buffers that will later hold mesh data. Specifically:

- Create a module (`ModuleResources`) with helpers to create **UPLOAD** and **DEFAULT** buffers.
- Fill a DEFAULT buffer through a **staging buffer** and a `CopyResource` command.
- Create a **vertex buffer** and an **index buffer** for a quad as a test.

### How to run

1. Use the same **Working Directory** as in Exercise 1.
2. Set `Exercise2` as **Command Arguments** (or `Exercise1 Exercise2` to run both).

Nothing is drawn yet. Success means no debug layer errors or warnings and no live objects reported on exit.

### Design decisions

- **`ModuleResources` is registered right after `ModuleD3D12`**, so its `cleanUp()` runs before the device is released. `ModuleExercise2` is registered after it for the same reason.
- **`CreateCommittedResource`** is used for every buffer, as the simplest method. `CreatePlacedResource` is left for a later optimization.
- **`createUploadBuffer` uses `GENERIC_READ` as the initial state**, not `COMMON` as slide 14 says, because resources in an UPLOAD heap must be created in that state (slide 19 does the same).
- **`createDefaultBuffer` creates the final buffer in `COMMON`.** D3D12 always creates buffers in `COMMON` and ignores any other requested initial state, reporting a warning (`CREATERESOURCE_STATE_IGNORED`). A `COMMON` buffer is implicitly promoted to `COPY_DEST` on its first copy, so no barrier is needed. The function fills a temporary UPLOAD staging buffer, records a `CopyResource` and **waits for the GPU before returning**, so the staging buffer is not destroyed while the GPU is still reading it.
- **`ModuleResources` has its own command allocator and command list**, since the ones in `ModuleD3D12` are tied to the per-frame cycle.

## Exercise 3 goal: graphics pipeline and drawing a triangle

Draw a red triangle on a gray background. This is the "Exercise 2" of the graphics pipeline slides, renumbered to follow this repository. Specifically:

- Create a **vertex buffer** and its **vertex buffer view** for a triangle whose vertices are already in clip space.
- Create an **empty root signature**.
- Write a **vertex shader** and a **pixel shader** in HLSL and compile them to DXIL from Visual Studio.
- Create the **pipeline state object (PSO)**.
- Record and submit the draw: set the PSO, root signature, vertex buffer, viewport, scissor and topology, then `DrawInstanced`.

### How to run

1. Use the same **Working Directory** as in Exercise 1.
2. Set `Exercise3` as **Command Arguments**.

### Design decisions

- **The exercise lives in its own module (`ModuleExercise3`)**, registered after `ModuleResources`. It receives `ModuleD3D12` for the command objects and `ModuleResources` to create the vertex buffer.
- **One private method per step** (`createVertexBuffer`, `createRootSignature`, `createPipelineState`).
- **The vertex buffer is created with `createDefaultBuffer`** from Exercise 2. The view is a plain struct (GPU address, size and stride), so it needs no descriptor heap.
- **Vertices are stored directly in clip space**, in clockwise order, which is the default front face in D3D12, so the default back-face culling keeps the triangle.
- **The root signature is empty** and only carries the `ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT` flag, because the shaders use no resources.
- **Shaders are compiled by Visual Studio with DXC** (Shader Model 6.5) into `.cso` files. `-Qembed_debug` is only set in Debug, as the slides recommend.
- **The PSO only holds the topology type (`TRIANGLE`)**. The concrete topology (`TRIANGLELIST`), the viewport and the scissor are set on the command list each frame, as the slides suggest, to avoid extra PSOs.
- **Viewport and scissor use the current window size every frame**, through `ModuleD3D12::getWindowSize()`, now public, so resizing needs no extra code.
- **No depth-stencil.** The depth-stencil state is left zeroed and no DSV is bound.
- **The command list is reset with the PSO**, since `CreateCommandList1` creates it without one.
- **The vertex buffer needs no barrier.** Buffers are created in `COMMON` and are implicitly promoted on first use.
- **`cleanUp()` waits for the GPU** before releasing the PSO, the root signature and the vertex buffer. Modules are cleaned in reverse order, so the wait in `ModuleD3D12::cleanUp()` would come too late.

## Exercise 4 goal: transformations, depth buffer and debug draw

Render the triangle in 3D through a camera, on top of a floor grid and the XYZ axes. This is the "Exercise 3" of the transformations slides, renumbered to follow this repository. Specifically:

- Compute the **Model, View and Projection** matrices on the CPU with SimpleMath.
- Pass the composed **MVP** matrix to the vertex shader as **root constants**.
- Transform the vertices from local space to clip space in the **vertex shader**.
- Create a **depth buffer** and its **depth-stencil view (DSV)**, and enable the depth test.
- Draw a **floor grid** and the **XYZ axes** with the framework's `DebugDrawPass`.

### How to run

1. Use the same **Working Directory** as in Exercise 1.
2. Set `Exercise4` as **Command Arguments** (or `Exercise4 Editor` to add the editor).

### Design decisions

- **The exercise lives in its own module (`ModuleExercise4`)**, so Exercise 3 stays unchanged. It reuses the vertex buffer, the triangle and the render pattern of Exercise 3.
- **The matrices follow SimpleMath's conventions**: right-handed, row vectors and row-major storage. The model is the identity, the camera is at `(0, 10, 10)` looking at the origin (`CreateLookAt`), and the projection uses a 45° vertical field of view with near and far planes at 0.1 and 1000 (`CreatePerspectiveFieldOfView`).
- **The aspect ratio is recomputed every frame** from the current window size, so resizing the window does not distort the scene.
- **Root constants instead of a constant buffer resource.** The root signature has one parameter with 16 32-bit values bound to `register(b0)`, set every frame with `SetGraphicsRoot32BitConstants` after the root signature.
- **The depth buffer lives in `ModuleD3D12`**, next to the back buffers, since it must match their size. It is exposed through `getDSVHandle()`.
- **The depth buffer is recreated on resize**, not resized. Unlike the swap chain buffers there is no `ResizeBuffers` for it, so the texture is released and created again with its DSV, after waiting for the GPU.
- **The exercise clears the depth buffer every frame** with 1.0, the same value as the optimized clear value, so the debug layer reports no warning. The PSO declares `D32_FLOAT` as `DSVFormat` and uses the default depth test (`LESS`).
- **The editor still binds only the render target**, because the ImGui pipeline declares no depth format.
- **`DebugDrawPass` is owned through `std::unique_ptr`**, and `cleanUp()` waits for the GPU before destroying it. Its pipelines expect a `D32_FLOAT` depth buffer, which is why depth is added before debug draw. Only one instance can exist at a time, because the framework keeps its implementation in a static pointer.
- **Debug draw is recorded after the triangle**, because `record` changes the PSO, the root signature and the viewport on the command list.
- **The green Y axis lies on the triangle's plane** (`z = 0`), so it may flicker where they overlap (z-fighting). This is expected, not a depth buffer error.

## Exercise 5 goal: textures

Load a texture from disk and draw it on a quad, with a camera to inspect it and dynamic samplers. This is the "Exercise 4" of the textures slides, renumbered to follow this repository, and it is the scene of Assignment 1. Specifically:

- Load an image with **DirectXTex**, generate its **mipmaps** if needed and upload every subresource to a DEFAULT texture through a staging buffer.
- Create a **shader resource view (SRV)** in a shader-visible descriptor heap.
- Sample the texture in the **pixel shader** with the texture coordinates of a **quad**.
- Create **dynamic samplers** in their own descriptor heap and switch them from **ImGui**.
- Add a **Unity-like editor camera**.

### How to run

1. Open the solution (`Engine/Source/Engine.sln`).
2. Set `Exercise5 Editor` as **Command Arguments**.

### Design decisions

- **The exercise lives in its own module (`ModuleExercise5`)**, a copy of Exercise 4 with a quad instead of the triangle. The quad has six vertices with texture coordinates from -0.2 to 1.2, so the address mode is visible at the borders.
- **`createTextureFromFile` lives in `ModuleResources`**, next to the buffer helpers, and reuses their command list, allocator and GPU wait. It follows the slides' steps: load, generate mipmaps, create the texture in `COPY_DEST`, create the staging buffer, `UpdateSubresources`, transition to `PIXEL_SHADER_RESOURCE`, execute and wait. COM is already initialized in `Engine.cpp`, so no extra `CoInitializeEx` is needed for WIC.
- **`ModuleShaderDescriptors` owns the single shader-visible CBV/SRV/UAV heap** (256 descriptors) and hands out slots with a linear allocator. Descriptors are allocated once in `init()` and never reset, because the texture SRV must live as long as the texture.
- **`ModuleSampler` owns a shader-visible sampler heap** with the four samplers the assignment asks for. The exercise only changes the GPU handle of the sampler table to switch between them.
- **Root signature:** the MVP as 16 root constants for the vertex shader (`b0`), one descriptor table with the SRV (`t0`) and one descriptor table with the sampler (`s0`) for the pixel shader. Both heaps are bound at the start of the frame by `ModuleShaderDescriptors` (see the DirectX 12 interfaces section).
- **`ModuleCamera` stores a pivot, a distance, a yaw and a pitch**, and computes the position from them. This keeps every control simple: free look rotates around the camera position, orbit rotates around the pivot, zoom changes the distance and focus moves the pivot to the geometry's center and sets the distance from its radius. The pitch is clamped just below 90° so `CreateLookAt` never gets a view direction parallel to the up vector.
- **The camera, the descriptor heap and the sampler heap are engine modules**, always registered after `ModuleResources`, so later exercises can reuse them. Exercise 4 keeps its fixed camera.
- **The ImGui window is drawn in `render()`.** The editor starts the ImGui frame in `preRender()` and records it in its own `render()`, and it is the last module, so the exercise's `render()` runs in between. The window is skipped when there is no ImGui context (no `Editor` argument).
- **The grid and the axes lie on the plane `y = 0` and the quad on `z = 0`**, so the X and Y axes may flicker where they overlap the quad (z-fighting).

## Editor goal: editor toolset with Dear ImGui

Add an in-engine editor built with Dear ImGui, following the "Editor Toolset" slides. Specifically:

- Integrate **Dear ImGui** (docking branch) with its Win32 and DirectX 12 backends.
- Draw the editor on top of whatever the active exercise renders.
- Add a **dockspace**, a **main menu bar** and a **console** that shows every `LOG`.
- Add a **Configuration** window with FPS and frame time graphs, window options and hardware information.
- Add an **About** window with the engine name, description, author, libraries and license.

### How to run

1. Use the same **Working Directory** as in Exercise 1.
2. Set `Exercise4 Editor` as **Command Arguments**.

`Editor` can be combined with any exercise and is always registered last, whatever the argument order. Without an exercise that clears the back buffer, the background behind the editor is undefined.

### Design decisions

- **ImGui is set up through the framework's `ImGuiPass`**, which already creates the context, the backends and the font, and shuts everything down in its destructor. Its font descriptor comes from `ModuleShaderDescriptors` (see the DirectX 12 interfaces section).
- **`ModuleEditor` is registered after the argument loop**, so it is always the last module: its `render()` draws on top of the exercise and its `cleanUp()` runs before the one in `ModuleD3D12`.
- **`Present` moved from the exercises to `ModuleD3D12::postRender()`.** The editor has to draw after the exercise and before the frame is presented. Presenting once per frame in the infrastructure module also means that running several exercises together no longer presents twice.
- **The dockspace covers the main viewport with `PassthruCentralNode`**, so the central area stays transparent and the scene remains visible. The menu bar is submitted before the dockspace so docked panels never cover it. `imgui.ini`, where ImGui saves the window layout, is ignored by Git.
- **`log()` also stores each message** in a `std::vector<std::string>` in `Globals.cpp`, instead of the `char*` vector suggested in the slides, so lines logged before the editor exists are kept. The console only auto-scrolls when it is already at the bottom.
- **The FPS and frame time graphs use the values `Application` already computes**, with a 100-sample history that drops the oldest sample when full.
- **Window options are applied in `postRender()`.** `SetWindowPos` sends `WM_SIZE` synchronously, which resizes the swap chain, so changes are applied once the frame has been presented. Fullscreen is borderless and covers the monitor; exclusive fullscreen is not implemented. The window placement is saved before entering fullscreen and restored on exit, so a maximized window comes back maximized. The slides' SDL-only options (brightness, icon) are left out.
- **Hardware information uses Win32 and DXGI instead of SDL**: `GetSystemInfo`, `GlobalMemoryStatusEx`, `IsProcessorFeaturePresent`, `DXGI_ADAPTER_DESC1` and `QueryVideoMemoryInfo`, through the new `ModuleD3D12::getAdapter()`.
- **The About window lists only the libraries the code currently uses.** The ImGui version comes from `IMGUI_VERSION`, so it stays up to date.

## Camera goal: game camera

Extend the editor camera following the "Game Camera" slides. Specifically:

- Express the camera as a **frustum** with a position, a front and an up vector, build the **view matrix** from them and apply **rotations with quaternions**.
- Add methods to set the **FOV** (horizontal and vertical), the **near and far planes**, the **position**, the **orientation** and a **look-at point**, and keep the image undistorted when the **window is resized**.
- Complete the **Unity-like controls**: move up and down with `Q`/`E`, pan with the middle mouse button and zoom with `Alt` + right mouse button.
- Expose the camera **settings in an editor window**: FOV, near and far planes, movement and rotation speed, and background colour.
- Draw the **world centre gizmo** with lines and **text** from debug draw.

### How to run

1. Open the solution and press F5. With no **Command Arguments**, the latest exercise starts with the editor. Set `Exercise5 Editor` to see the camera with the textured quad.
2. The controls are listed in **Help > Controls**, and the settings are in the **Camera** section of the Configuration window.

### Design decisions

- **No new exercise module.** Everything the slides ask for extends `ModuleCamera`, `ModuleEditor` and Exercise 5, which already has the grid and the axes.
- **The camera stores a position, front, up and right vectors, and a distance**, instead of the pivot, yaw and pitch of Exercise 5, so the slides' code can be used as given. The distance keeps the pivot (`position + front * distance`) for orbit, zoom and focus.
- **The view matrix is `CreateWorld(position, front, up).Invert()`.** Slide 16 builds it with `CreateWorld` alone, but that function returns the world matrix of the camera, and the view matrix is its inverse. The result is the same as the previous `CreateLookAt`.
- **The rotation code of slide 17 is adapted to SimpleMath.** It comes from MathGeoLib: `Normalized()` becomes `Normalize(result)`, and `rotationDelta * vector` becomes `Vector3::Transform(vector, rotationDelta)`. Right is recomputed as the cross product of front and up, as the slide says, and up is then recomputed from right and front, so the vectors stay orthonormal after many rotations.
- **Pitch rotates around the camera's right vector and yaw around the world Y axis.** The table of slide 20 uses a Z-down convention and recommends the world Z axis; with SimpleMath (Y up) that axis would roll the camera. Pitch is applied first, so right stays horizontal and the horizon never tilts. The pitch is read from `asin(front.y)` and clamped just below 90°.
- **The camera follows HOR+.** Slide 5 recommends HOR+, while slide 14 says the vertical FOV should change with the aspect ratio. The camera stores the vertical FOV, and `setHorizontalFOV` converts a horizontal value with the current aspect ratio (`vFOV = 2·atan(tan(hFOV/2) / aspect)`). On resize the vertical FOV is kept and the horizontal FOV adapts, so wider windows see more on the sides.
- **Setters validate their values**: FOV between 1° and 179°, near plane at least 0.01, far plane beyond the near plane and speeds not negative. `lookAt` and `setOrientation` do nothing when front and up are parallel, which would produce NaNs.
- **`lookAt(x, y, z)` keeps the slide's signature.** It uses the world Y axis as up, like `CreateLookAt`, and sets the distance to the target, so the target becomes the pivot.
- **`Q`/`E` move along the world vertical axis**, "in absolute values" as slide 19 says. `E` goes up and `Q` down, as in Unity.
- **Pan uses only the middle mouse button.** Slide 18 says "left/middle click", but in Unity the left button only pans with the Hand tool, and here it is used for orbit and will be needed for picking. The pan speed is the size of one pixel at the pivot distance (`2·distance·tan(vFOV/2) / height`), so the scene follows the cursor at any distance.
- **`Alt` + right mouse button zooms by 1% of the pivot distance per pixel**, so it feels the same close and far away. The wheel and the drag share `zoom(amount)`, which never moves past the pivot.
- **Mouse input is not scaled by delta time**, because a mouse delta is already the movement of that frame. Keyboard movement is.
- **Delta time comes from `getElapsedMilis()`**, the single frame time of the framework. A separate high-resolution clock in the camera was tried and dropped: it only improves precision at high frame rates and would duplicate the time source. The integer milliseconds can cause slight stutter at high frame rates.
- **The background colour belongs to the camera**, as in Unity, and Exercise 5 clears the back buffer with it. It uses SimpleMath's `Color`, which converts to `const float*` for `ClearRenderTargetView`.
- **The settings are a Camera section of the Configuration window**, next to Window and Hardware. `ModuleEditor` receives the camera through its constructor. The vertical and horizontal FOV sliders are linked through the aspect ratio, since only one of them is free. Changes are applied in the editor's `preRender()`, after the camera update, so they show one frame later.
- **The axis labels use `dd::projectedText`.** `DebugDrawPass` only creates the font texture when it receives a descriptor, so Exercise 5 allocates one from `ModuleShaderDescriptors`; the heap is already bound before `record`. Labels behind the camera (`w <= 0`) are skipped, because `projectedText` would mirror them onto the screen. The text is white because the framework's text pixel shader ignores the vertex colour, and the framework code is not modified.
- **A Controls window under Help** lists every camera control in a table, so the controls can be checked without the README.
- **The About window now lists DirectXTex** (version read from `DIRECTX_TEX_VERSION`), **debug_draw** and **DirectX-Headers**, the libraries the code uses since Exercises 4 and 5.
- **Z-fighting (slide 13) is not addressed.** The usual fix with a float depth buffer is reverse-Z, but it would change every PSO, including the framework's `DebugDrawPass`.

## Exercise 6 goal: geometry loading and basic material

Load the glTF **Duck** and draw it with its base colour texture. This is the "Exercise 5" of the "Geometry Loading and Basic Material" slides, renumbered to follow this repository. Specifically:

- Load glTF files with **tinyGLTF** and read their data through **buffers, buffer views and accessors**.
- Add **`Model`**, **`Mesh`** and **`BasicMaterial`** classes. Each mesh has a **vertex buffer** and an optional **index buffer**, and each material has a colour and an optional texture.
- Bind a **null descriptor** when a material has no texture.
- Send the material data to the pixel shader in a **constant buffer**, bound as a root descriptor.
- Render counter-clockwise front faces, as glTF defines them.
- Edit the **model matrix** (translation, rotation and scale) with **ImGui** and **ImGuizmo**.

### How to run

1. Open the solution and set `Exercise6 Editor` as **Command Arguments**.
2. Press F5.
3. To load another sample model, change `MODEL_FILE` in `ModuleExercise6.cpp`. The Box models need a `MODEL_SCALE` of 1.

### Design decisions

- **The exercise lives in its own module (`ModuleExercise6`)**, so Exercise 5 stays available. It draws the same grid, axes and labels.
- **`tiny_gltf.h` is only included through `GltfUtils.h`**, which defines the configuration macros of slide 10. Those macros change the `TinyGLTF` class, so every file must see the same ones. `TINYGLTF_IMPLEMENTATION` is defined only in `GltfUtils.cpp`.
- **`loadAccessorData` has an extra parameter with the expected component type.** Slide 21 asks for that check, but the signature of slide 22 does not receive the type. It defaults to `FLOAT`, so the vertex attribute calls stay as in the slides, and only the index call passes it.
- **One `Mesh` per glTF primitive**, as in slide 14. Primitives that are not triangles are skipped with a log message.
- **`MaterialData` is aligned to 256 bytes.** Slide 39 calls `createDefaultBuffer` with a size of 256, but the structure takes 20 bytes and the function copies the whole size, so it would read out of bounds. With `alignas` the structure really has the size of the constant buffer.
- **A null SRV is used instead of a 1x1 white texture**, so the shader keeps the `hasColourTex` flag of slide 37. Every descriptor in a bound table is initialized, as resource binding Tier 1 requires.
- **Primitives without a material use a default one**, white and without texture, as the glTF specification says. It is only created when it is needed.
- **Root signature:** the MVP as root constants (`b0`), the material constant buffer as a root descriptor (`b1`), one table with the texture SRV (`t0`) and one table with the samplers. The sampler table covers the four samplers, as in slide 49, so it must start at the first one, and the shader always uses `LINEAR_WRAP`.
- **Node transforms are ignored**, as the slides say. The Duck stores a scale of 0.01 in its root node, so the exercise sets the same scale in the model matrix (`MODEL_SCALE`).
- **The transform is stored as translation, rotation and scale**, and the matrix is built from them. Reading the angles back from the matrix every frame would lock the Y rotation at 90°, because `DecomposeMatrixToComponents` only returns that angle between -90° and 90°. Angles are kept between 0° and 360°, and the scale is limited because zero hides the model and a negative value flips its faces.
- **The gizmo is disabled while the camera controls are in use** (`Alt`, right or middle mouse button). ImGuizmo captures the mouse when it is hovered, which would stop the camera in the middle of a movement.
- **The focus point is constant.** It is the centre of the Duck at its initial scale, taken from the `min` and `max` of its position accessor, so `F` does not follow the model when it is moved.
- **`Model` is released in `cleanUp()`**, after waiting for the GPU, so its buffers and textures are freed before the device.
- **Only external `.gltf` files are supported.** `.glb` files and embedded images are not, because tinyGLTF's image loading is disabled and textures are loaded with `createTextureFromFile`.
- **The sample models come from the Khronos glTF Sample Assets repository**, and their licenses are in the `Licences` folder.

## PIX exercise goal: annotate and debug a frame

Make the frames of the engine easy to read in **PIX on Windows**. This is the exercise of the "Debugging With PIX" slides, and it uses the Duck scene of Exercise 6. Specifically:

- Wrap each **render pass** in `BEGIN_EVENT` / `END_EVENT`, so it appears as a group in the Event List and the Timeline.
- Give a **debug name** to the resources, the descriptor heaps, the command objects, the root signature and the pipeline state.
- Compile the shaders with **debug information**, so PIX shows their HLSL source.

### How to run

1. Build the solution in **Debug x64**. The PIX events do not exist in Release.
2. In PIX, select **Launch Process > Win32** and choose `Engine/Source/build/out/x64/Debug/EngineVAT.exe`.
3. Set the **Working Directory** to `Engine/Game`. `WinPixEventRuntime.dll` and the assets are loaded from there, so the engine does not start without it.
4. Set `Exercise6 Editor` as arguments, set **Capture Type** to **GPU Capture** and launch.
5. Press `F11` in the engine window, open the capture and press **Start Analysis**, which needs the Windows **developer mode**.

### Design decisions

- **No new exercise module.** The exercise debugs the existing scene, so it only adds events and names to the current code.
- **Only the model pass needed a new event.** `DebugDrawPass` and `ImGuiPass` already had theirs. The event also covers the root signature, constants and samplers set before the mesh loop of slide 21, because they belong to the pass.
- **The buffer functions of `ModuleResources` have a mandatory name parameter**, as slide 23 asks, so no buffer can be created without one. `createTextureFromFile` has no extra parameter because it already receives the path, which is the name the slide suggests.
- **The names of the model buffers come from the glTF file** (`LOD3spShape` and `blinn3-fx` in the Duck), so they work with any model and can be searched in the file. A suffix tells the vertex, index and constant buffers apart. Accented characters would not be displayed correctly, because the conversion to wide characters is only valid for ASCII.
- **Back buffers are named with their index**, instead of sharing one name as in slide 23. They and the depth buffer are named where they are created, so they keep their names after a resize. The swap chain is a DXGI object and has no `SetName`.
- **The result of `SetName` is not checked.** A missing debug name should not stop the engine.
- **Shader debug information is set once in the Debug x64 defaults of `Engine.vcxproj`** (`-Zi` and `-Qembed_debug`, slide 20), so every `.hlsl` file inherits it.
- **PIX still reports six shaders without symbols.** They belong to `DebugDrawPass` and ImGui, which compile their HLSL from strings at runtime without debug information. They were left as they are because they are framework and library code.
- **Attaching to a running process is not supported.** It needs `PIXLoadLatestWinPixGpuCapturerLibrary` before any D3D12 call (slide 6), and launching the engine from PIX is enough for this exercise.
- **There is no Profile configuration.** Slide 22 recommends one for timings, but `Globals.h` sets `USE_PIX` to 0 outside Debug.
- **`ModuleD3D12` opens and closes the command list of the frame.** `preRender` resets it and moves the back buffer to `RENDER_TARGET`, and `postRender` moves it to `PRESENT`, closes it and executes it. The other modules only record their commands in `render()`, and Exercises 3 to 6 set their PSO with `SetPipelineState` instead of passing it to `Reset`. Before, the exercise and the editor recorded one list each, so the back buffer went to `PRESENT` and straight back to `RENDER_TARGET` between them.
- **The depth buffer is created with `DENY_SHADER_RESOURCE`**, because no shader reads it. An effect that samples the depth would need to remove the flag.

### Results

Captured in Debug x64 on an integrated Intel GPU, with the Duck scene and the editor open.

**Timing.** The GPU needed about 292 µs for the frame, before the two changes suggested by the warnings. The values are approximate, read from the Timeline:

| Event | Time | Share |
|---|---|---|
| ImGui Pass | 171 µs | 59% |
| ClearRenderTargetView | 46 µs | 16% |
| Model Render Pass | 33 µs | 11% |
| ClearDepthStencilView | 20 µs | 7% |
| DebugDraw Pass | 15 µs | 5% |

The most expensive pass is the **editor**, about five times the cost of the Duck.

**Pixel History.** A pixel of the Duck is written twice: the clear sets the grey background (0.2, 0.2, 0.2) and the draw of the Duck sets the yellow of its texture (1, 0.847, 0).

**Debug Pixel.** The debugger stops in the `return` of `Exercise6PS.hlsl` with `coord = (0.929, 0.541)`, the texture coordinates of that pixel.

**Warnings.** The debug layer reported nothing. The warnings analysis reported five suggestions, and two remain:

| Warning | Result |
|---|---|
| Redundant transitions to unused state | Fixed: one command list per frame |
| Redundant SetPipelineState calls | Gone after the same change |
| Potential DENY_SHADER_RESOURCE additions | Fixed in the depth buffer |
| Depth stencil format unused | Not changed: the text PSO of the framework's `DebugDrawPass` declares a depth format with the depth test disabled |
| Potential clear color optimizations | Not changed: the background colour is a camera setting, and a swap chain cannot be given an optimized clear value |

## Shaders goal: runtime compilation with DXC

The "Shaders (HLSL)" slides are theory and have no exercise. This applies two of their topics to the Duck scene of Exercise 6:

- Shader **entry points** with their own name (slides 33 to 35).
- **Runtime compilation** with the DXC API (slides 42, 44 and 46), used to reload the shaders without restarting the engine.

### How to run

1. Open the solution, set `Exercise6 Editor` as **Command Arguments** and press F5.
2. Edit and save `Exercise6PS.hlsl` or `Exercise6VS.hlsl`.
3. Press **Reload shaders** in the **Geometry Viewer** window. The result and the compilation errors are shown in the console.

### Design decisions

- **The engine still starts with the `.cso` files** compiled by Visual Studio. The `.hlsl` sources are only needed to reload.
- **`compileShader` follows slide 46**, but it checks the result of `Compile` before using it, and it only adds the debug options in Debug, as slide 47 says.
- **If a shader does not compile, the previous pipeline state is kept**, so a mistake does not stop the engine.
- **The engine waits for the GPU before replacing the pipeline state**, because the previous frames may still be using it.
- **`dxcompiler.dll` and `dxil.dll` are copied from the Windows SDK** next to the executable after each build. The engine does not start without `dxcompiler.dll`.
- **The buffer views of slides 25 to 27 are not implemented**, because no shader uses those buffers yet.

## DirectX 12 interfaces goal: one descriptor heap per frame

The "DirectX 12 Interfaces Recap" slides review the command objects, the pipeline state, the root signature and the descriptor heaps. Their only practice is to inspect a draw in PIX. Comparing them with the engine showed that slide 10 was not followed: the frame bound **two CBV/SRV/UAV heaps**, one for the scene and another one for ImGui. Specifically:

- Bind the **descriptor heaps once per frame**, for all the modules.
- Move the **ImGui font descriptor** to the shared heap.
- Inspect the **root arguments** and the **descriptor heaps** of the Duck draw in PIX (slide 12).

### How to run

1. Build the solution in **Debug x64** and take a **GPU Capture**, as explained in the PIX section.
2. In the **Events** list, turn off the `!G` filter and search for `SetDescriptorHeaps`. There is only one call, at the start of the frame.
3. Select the `DrawIndexedInstanced` of the **Model Render Pass** and open the **Pipeline** tab to see its root arguments.

### Design decisions

- **`ModuleShaderDescriptors::preRender` binds the two heaps**, right after `ModuleD3D12` opens the command list. Exercises 5 and 6 no longer call `SetDescriptorHeaps`, and new modules only have to set their tables.
- **Both heaps go in the same call**, because each `SetDescriptorHeaps` replaces the heaps of the previous one. Slide 10 only binds one heap because it uses a static sampler. For this reason `ModuleShaderDescriptors` receives `ModuleSampler`, which is now created first.
- **`ImGuiPass` was not modified.** It only creates and binds its own heap when it receives no descriptor, so `ModuleEditor` allocates one and passes it to the constructor.
- **The sampler table is kept** instead of the static sampler of slides 8 and 10, because the geometry loading exercise asks for a table with the four samplers.
- **The frame is still recorded in one thread.** Slide 2 mentions one command list per thread, but there are too few draws to need it.

### Root arguments of the Duck draw

The root signature of Exercise 6 uses 20 of the 64 DWORDs available:

| Parameter | Register | Type | Size | Value |
|---|---|---|---|---|
| 0 | `b0` | Root constants | 16 DWORDs | MVP matrix |
| 1 | `b1` | Root CBV | 2 DWORDs | Address of `blinn3-fx Constant Buffer` |
| 2 | `t0` | Descriptor table | 1 DWORD | Slot 0 of `Shader Descriptor Heap` |
| 3 | `s0` | Descriptor table | 1 DWORD | Slot 0 of `Sampler Descriptor Heap` (`LINEAR_WRAP`) |

`Shader Descriptor Heap` has three descriptors in use: the texture of the Duck (0), the debug draw glyphs (1) and the ImGui font (2).

### Results

Captured in Debug x64 on an integrated Intel GPU with the **Stable power** option, with the Duck scene and the editor open. The times of the passes are approximate, read from the Timeline:

| | Before | After |
|---|---|---|
| `SetDescriptorHeaps` calls | 2 | 1 |
| Frame | 149 µs | 133 µs |
| ImGui Pass | 62 µs | 51 µs |
| ClearRenderTargetView | 40 µs | 38 µs |
| ClearDepthStencilView | 17 µs | 14 µs |
| Model Render Pass | 20 µs | 21 µs |
| DebugDraw Pass | 10 µs | 8 µs |

The **ImGui pass is about 11 µs faster**, and almost all of the difference is in its first draw, the one that followed the heap change (from 23 to 12 µs). This agrees with the documentation of `SetDescriptorHeaps`, which warns that changing heaps can flush the pipeline on some hardware. The passes that did not change also vary between 1 and 3 µs, so not all of the 16 µs of the frame come from this change. There is only one capture of each version, so the values aren't 100% true and should do more testing on this times with more captures.

## Exercise 7 goal: Phong shading

Light the **Duck** with a directional light and the **Phong** model, with every parameter editable at runtime. This is the "Exercise 6" of the "Shading" slides, renumbered to follow this repository. Specifically:

- Evaluate the **ambient, diffuse and specular** terms per fragment, in world space.
- Add the **vertex normals** to the vertex buffer and transform them with the **normal matrix**.
- Add the Phong attributes (`Kd`, `Ks` and `shininess`) to the **material**.
- Add a **ring buffer** (`ModuleRingBuffer`) for the constants that change every frame.
- Send the constants in two root descriptors: **`PerInstance`** (matrices and material) and **`PerFrame`** (light and camera position).
- Edit the light and the material with **ImGui**.

### How to run

1. Open the solution and press F5. With no **Command Arguments** this scene starts with the editor.
2. Or set `Exercise7 Editor` as **Command Arguments**.
3. Press `F` to focus the Duck, and use the **Light** and **Material** sections of the **Geometry Viewer Options** window.
4. To change the shaders, edit and save `Exercise7PS.hlsl` or `Exercise7VS.hlsl` and press **Reload shaders**.

### Design decisions

- **The exercise lives in its own module (`ModuleExercise7`)**, so Exercise 6 stays available. The grid, axes, gizmo, transform controls and shader reloading are the same.
- **`BasicMaterial` was extended** instead of adding another class, because slide 36 asks to update the existing material. It keeps the constant buffer that Exercise 6 uses, and the Phong data is copied to the ring buffer every frame.
- **The initial values are the ones in the picture of slide 2**, including `Kd = 0.85` and `Ks = 0.35`. Their sum is greater than 1, which slide 14 recommends to avoid, so it is not enforced in the window.
- **Root signature:** the MVP as root constants (`b0`), `PerInstance` (`b1`) and `PerFrame` (`b2`) as root descriptors, one table with the texture SRV (`t0`) and one with the samplers (`s0`). It uses 22 of the 64 DWORDs. With the three matrices as root constants, they alone would take 48.
- **The normal matrix is uploaded without transposing it.** It is the inverse transpose of the model matrix, and HLSL expects transposed matrices, so the two transposes cancel out and only the inverse is left.
- **The pixel shader is not in the slides**, which only give the equation. The specular term is skipped when the surface faces away from the light (slide 16), and the base of `pow` is clamped to zero (slide 12).
- **The light direction is normalized on the CPU every frame**, on the copy sent to the shader. The **Normalize** button of slide 2 only updates the values shown in the window.
- **`shininess` starts at 1**, because `pow(0, 0)` is not well defined in HLSL.
- **Ring buffer: the tail also returns to 0 when everything is free.** Slide 29 only says to allocate from 0. If only the head moved, the memory before the old tail would look like the only free one.
- **Ring buffer: the memory discarded at the end counts as memory of the frame**, as in slide 29, so it is reclaimed with the rest. When there is no space left, `allocBuffer` returns `false`, a message is logged and the mesh is not drawn.
- **Ring buffer: memory is reclaimed in `preRender`**, after `ModuleD3D12` has waited for the last frame that used the same back buffer. `cleanUp()` waits for the GPU too, because modules are cleaned in reverse order and the buffer is released before the wait of `ModuleD3D12`.
- **Models without normals are still loaded**, with a message in the console, because `NORMAL` is optional in glTF.
- **The light is part of `PerFrame`** instead of a structured buffer, because there is only one.