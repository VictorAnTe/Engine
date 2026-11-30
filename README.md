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