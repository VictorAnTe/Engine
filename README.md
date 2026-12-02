# EngineDX

3D game engine built with **DirectX 12**, developed step by step as part of the master's practical exercises. Each exercise builds on the previous one and is marked with a Git tag.

## Exercise 0 goal: DirectX 12 initialization

Leave the engine with a DirectX 12 foundation ready for rendering in later exercises. Specifically:

- Create a module (`ModuleD3D12`) that **initializes and releases** the core D3D12 objects.
- Enable DirectX **debugging tools** (Debug Layer, Info Queue) to catch incorrect API usage during development.
- Select the **highest-performance GPU** reported by Windows and create the D3D12 **device**, the context from which almost every other D3D12 object will be created.
- Verify on shutdown that **no DirectX objects are leaked**.

### Design decisions

- **One private method per step** (`createFactory`, `createAdapter`, `createDevice`, `setupInfoQueue`) instead of a long `init()`.
- **`HRESULT` checked on every call.** The course slides don't do it, but a silent failure during DirectX initialization is hard to trace. If any step fails, `init()` returns `false` and the application does not start.
- **`factory`, `adapter` and `device` are `ComPtr` class members**, not locals, so they live as long as the module. Only the adapter is needed to create the device; the factory is kept for later use. Members are declared in creation order so they are destroyed in reverse order.
- **`#if defined(_DEBUG)` inside the functions, not in the `.h`.** The class interface is identical in Debug and Release, and the conditional code lives in the **.cpp** file.
- **High-performance adapter preference.** `EnumAdapterByGpuPreference` with `DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE` returns the adapter Windows ranks highest.
- **Explicit release in `cleanUp()`**, in reverse creation order (`device`, `adapter`, `factory`). `ComPtr` would do it automatically, but this makes the order deterministic, guarantees everything is freed before `ReportLiveObjects`.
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
- **`createDefaultBuffer` creates the final buffer in `COPY_DEST`**, fills a temporary UPLOAD staging buffer, records a `CopyResource` and **waits for the GPU before returning**, so the staging buffer is not destroyed while the GPU is still reading it.
- **`ModuleResources` has its own command allocator and command list**, since the ones in `ModuleD3D12` are tied to the per-frame cycle.