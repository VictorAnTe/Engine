#include "Globals.h"
#include "ModuleD3D12.h"

bool ModuleD3D12::init()
{
#if defined(_DEBUG)
    ComPtr<ID3D12Debug> debugInterface;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface))))
    {
        debugInterface->EnableDebugLayer();
    }
#endif

    if (!createFactory())
    {
        return false;
    }

    if (!createAdapter())
    {
        return false;
    }

    if (!createDevice())
    {
        return false;
    }

    if (!createCommandQueue())
    {
        return false;
    }

    if (!createCommandAllocator())
    {
        return false;
    }

    if (!createCommandList())
    {
        return false;
    }

    if (!createSwapChain())
    {
        return false;
    }

    if (!createRTVDescriptorHeap())
    {
        return false;
    }

    if (!createRenderTargetViews())
    {
        return false;
    }

    if (!createDSVDescriptorHeap())
    {
        return false;
    }

    if (!createDepthBuffer())
    {
        return false;
    }

    if (!createFence())
    {
        return false;
    }

#if defined(_DEBUG)
    setupInfoQueue();
#endif

    return true;
}

bool ModuleD3D12::createFactory()
{
#if defined(_DEBUG)
    UINT factoryFlags = DXGI_CREATE_FACTORY_DEBUG;
#else
    UINT factoryFlags = 0;
#endif

    if (FAILED(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&factory))))
    {
        return false;
    }

    return true;
}

bool ModuleD3D12::createAdapter()
{
    if (FAILED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter))))
    {
        return false;
    }

    return true;
}

bool ModuleD3D12::createDevice()
{
    if (FAILED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device))))
    {
        return false;
    }

    return true;
}

bool ModuleD3D12::createCommandQueue()
{
    D3D12_COMMAND_QUEUE_DESC desc = {};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

    if (FAILED(device->CreateCommandQueue(&desc, IID_PPV_ARGS(&commandQueue))))
    {
        return false;
    }

    commandQueue->SetName(L"Graphics Command Queue");

    return true;
}

bool ModuleD3D12::createCommandAllocator()
{
    for (unsigned i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocators[i]))))
        {
            return false;
        }

        commandAllocators[i]->SetName((L"Command Allocator " + std::to_wstring(i)).c_str());
    }

    return true;
}

bool ModuleD3D12::createCommandList()
{
    if (FAILED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList))))
    {
        return false;
    }

    commandList->SetName(L"Frame Command List");

    return true;
}

bool ModuleD3D12::createSwapChain()
{
    unsigned windowWidth, windowHeight;
    getWindowSize(windowWidth, windowHeight);

    DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
    swapChainDesc.Width = windowWidth;
    swapChainDesc.Height = windowHeight;
    swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.Stereo = FALSE;
    swapChainDesc.SampleDesc = { 1, 0 };
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.BufferCount = FRAMES_IN_FLIGHT;
    swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
    swapChainDesc.Flags = 0;

    ComPtr<IDXGISwapChain1> swapChain1;
    if (FAILED(factory->CreateSwapChainForHwnd(commandQueue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain1)))
    {
        return false;
    }

    if (FAILED(swapChain1.As(&swapChain)))
    {
        return false;
    }

    return true;
}

bool ModuleD3D12::createRTVDescriptorHeap()
{
    D3D12_DESCRIPTOR_HEAP_DESC desc = {};
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    desc.NumDescriptors = FRAMES_IN_FLIGHT;
    desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    if (FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&rtvDescriptorHeap))))
    {
        return false;
    }

    rtvDescriptorHeap->SetName(L"RTV Descriptor Heap");
    rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    return true;
}

bool ModuleD3D12::createRenderTargetViews()
{
    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(rtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart());

    for (unsigned i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        if (FAILED(swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]))))
        {
            return false;
        }

        backBuffers[i]->SetName((L"Back Buffer " + std::to_wstring(i)).c_str());

        device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, rtvHandle);
        rtvHandle.Offset(1, rtvDescriptorSize);
    }

    return true;
}

bool ModuleD3D12::createDSVDescriptorHeap()
{
    D3D12_DESCRIPTOR_HEAP_DESC desc = {};
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    desc.NumDescriptors = 1;
    desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    if (FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&dsvDescriptorHeap))))
    {
        return false;
    }

    dsvDescriptorHeap->SetName(L"DSV Descriptor Heap");

    return true;
}

bool ModuleD3D12::createDepthBuffer()
{
    unsigned windowWidth, windowHeight;
    getWindowSize(windowWidth, windowHeight);

    CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, windowWidth, windowHeight, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL | D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE); // Never read from a shader

    D3D12_CLEAR_VALUE clearValue = {};
    clearValue.Format = DXGI_FORMAT_D32_FLOAT;
    clearValue.DepthStencil.Depth = 1.0f;
    clearValue.DepthStencil.Stencil = 0;

    if (FAILED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthBuffer))))
    {
        return false;
    }

    depthBuffer->SetName(L"Depth Buffer");

    device->CreateDepthStencilView(depthBuffer.Get(), nullptr, dsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart());

    return true;
}

bool ModuleD3D12::createFence()
{
    if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))))
    {
        return false;
    }

    fence->SetName(L"Frame Fence");

    event = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (event == nullptr)
    {
        return false;
    }

    return true;
}

void ModuleD3D12::getWindowSize(unsigned& width, unsigned& height) const
{
    RECT clientRect;
    GetClientRect(hWnd, &clientRect);

    width = unsigned(clientRect.right - clientRect.left);
    height = unsigned(clientRect.bottom - clientRect.top);
}

#if defined(_DEBUG)
void ModuleD3D12::setupInfoQueue()
{
    ComPtr<ID3D12InfoQueue> infoQueue;
    if (SUCCEEDED(device.As(&infoQueue)))
    {
        infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
        infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
        infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
    }
}
#endif

void ModuleD3D12::preRender()
{
    currentIndex = swapChain->GetCurrentBackBufferIndex();
    waitForFence(fenceValues[currentIndex]);
    commandAllocators[currentIndex]->Reset();

    // Open the command list of the frame. The other modules only record their commands in render()
    commandList->Reset(commandAllocators[currentIndex].Get(), nullptr);

    const CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(getCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);
}

void ModuleD3D12::postRender()
{
    const CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(getCurrentBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();

    ID3D12CommandList* commandLists[] = { commandList.Get() };
    commandQueue->ExecuteCommandLists(_countof(commandLists), commandLists);

    swapChain->Present(1, 0);

    commandQueue->Signal(fence.Get(), ++fenceValue);
    fenceValues[currentIndex] = fenceValue;
}

void ModuleD3D12::waitForFence(UINT64 value)
{
    if (fence->GetCompletedValue() >= value)
    {
        return;
    }

    fence->SetEventOnCompletion(value, event);
    WaitForSingleObject(event, INFINITE);
}

void ModuleD3D12::resize(unsigned width, unsigned height)
{
    if (width == 0 || height == 0)
    {
        return;
    }

    waitForGPU();

    for (unsigned i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        backBuffers[i].Reset();
    }

    depthBuffer.Reset();

    if (FAILED(swapChain->ResizeBuffers(FRAMES_IN_FLIGHT, width, height, DXGI_FORMAT_UNKNOWN, 0)))
    {
        return;
    }

    createRenderTargetViews();
    createDepthBuffer();
}

void ModuleD3D12::waitForGPU()
{
    commandQueue->Signal(fence.Get(), ++fenceValue);
    waitForFence(fenceValue);
}

ID3D12Resource* ModuleD3D12::getCurrentBackBuffer() const
{
    return backBuffers[swapChain->GetCurrentBackBufferIndex()].Get();
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getCurrentRTVHandle() const
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(rtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart(), swapChain->GetCurrentBackBufferIndex(), rtvDescriptorSize);
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getDSVHandle() const
{
    return dsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
}

bool ModuleD3D12::cleanUp()
{
    // Release D3D12/DXGI objects explicitly, in reverse order of creation.
    // 
    // ComPtr would release them automatically on destruction, but doing it here
    // makes the order deterministic and independent of when the module is
    // deleted.
    // 
    // It also guarantees everything is freed before ReportLiveObjects
    // runs, and gives us a single place to add future objects that must be released
    // before the device.

    if (commandQueue && fence && event)
    {
        waitForGPU();
    }

    if (event != nullptr)
    {
        CloseHandle(event);
        event = nullptr;
    }

    fence.Reset();

    depthBuffer.Reset();
    dsvDescriptorHeap.Reset();

    for (unsigned i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        backBuffers[i].Reset();
    }

    rtvDescriptorHeap.Reset();
    swapChain.Reset();
    commandList.Reset();
    for (unsigned i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        commandAllocators[i].Reset();
    }
    commandQueue.Reset();

    device.Reset();
    adapter.Reset();
    factory.Reset();

    return true;
}