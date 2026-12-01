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

    return true;
}

bool ModuleD3D12::createCommandAllocator()
{
    if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator))))
    {
        return false;
    }

    return true;
}

bool ModuleD3D12::createCommandList()
{
    if (FAILED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList))))
    {
        return false;
    }

    return true;
}

void ModuleD3D12::getWindowSize(unsigned& width, unsigned& height)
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

    commandList.Reset();
    commandAllocator.Reset();
    commandQueue.Reset();

    device.Reset();
    adapter.Reset();
    factory.Reset();

    return true;
}