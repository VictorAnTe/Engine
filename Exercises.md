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

1. Open the solution and press F5. With no **Command Arguments** this scene starts with the editor.
2. Or set `Exercise5 Editor` as **Command Arguments**.

### Design decisions

- **The exercise lives in its own module (`ModuleExercise5`)**, a copy of Exercise 4 with a quad instead of the triangle. The quad has six vertices with texture coordinates from -0.2 to 1.2, so the address mode is visible at the borders.
- **`createTextureFromFile` lives in `ModuleResources`**, next to the buffer helpers, and reuses their command list, allocator and GPU wait. It follows the slides' steps: load, generate mipmaps, create the texture in `COPY_DEST`, create the staging buffer, `UpdateSubresources`, transition to `PIXEL_SHADER_RESOURCE`, execute and wait. COM is already initialized in `Engine.cpp`, so no extra `CoInitializeEx` is needed for WIC.
- **`ModuleShaderDescriptors` owns the single shader-visible CBV/SRV/UAV heap** (256 descriptors) and hands out slots with a linear allocator. Descriptors are allocated once in `init()` and never reset, because the texture SRV must live as long as the texture.
- **`ModuleSampler` owns a shader-visible sampler heap** with the four samplers the assignment asks for. The exercise only changes the GPU handle of the sampler table to switch between them.
- **Root signature:** the MVP as 16 root constants for the vertex shader (`b0`), one descriptor table with the SRV (`t0`) and one descriptor table with the sampler (`s0`) for the pixel shader. Both heaps are bound every frame with `SetDescriptorHeaps` before the tables.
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

- **ImGui is set up through the framework's `ImGuiPass`**, which already creates the descriptor heap, the context, the backends and the font, and shuts everything down in its destructor.
- **`ModuleEditor` is registered after the argument loop**, so it is always the last module: its `render()` draws on top of the exercise and its `cleanUp()` runs before the one in `ModuleD3D12`.
- **`Present` moved from the exercises to `ModuleD3D12::postRender()`.** The editor has to draw after the exercise and before the frame is presented. Presenting once per frame in the infrastructure module also means that running several exercises together no longer presents twice.
- **The dockspace covers the main viewport with `PassthruCentralNode`**, so the central area stays transparent and the scene remains visible. The menu bar is submitted before the dockspace so docked panels never cover it. `imgui.ini`, where ImGui saves the window layout, is ignored by Git.
- **`log()` also stores each message** in a `std::vector<std::string>` in `Globals.cpp`, instead of the `char*` vector suggested in the slides, so lines logged before the editor exists are kept. The console only auto-scrolls when it is already at the bottom.
- **The FPS and frame time graphs use the values `Application` already computes**, with a 100-sample history that drops the oldest sample when full.
- **Window options are applied in `postRender()`.** `SetWindowPos` sends `WM_SIZE` synchronously, which resizes the swap chain, so changes are applied once the frame has been presented. Fullscreen is borderless and covers the monitor; exclusive fullscreen is not implemented. The window placement is saved before entering fullscreen and restored on exit, so a maximized window comes back maximized. The slides' SDL-only options (brightness, icon) are left out.
- **Hardware information uses Win32 and DXGI instead of SDL**: `GetSystemInfo`, `GlobalMemoryStatusEx`, `IsProcessorFeaturePresent`, `DXGI_ADAPTER_DESC1` and `QueryVideoMemoryInfo`, through the new `ModuleD3D12::getAdapter()`.
- **The About window lists only the libraries the code currently uses.** The ImGui version comes from `IMGUI_VERSION`, so it stays up to date.
