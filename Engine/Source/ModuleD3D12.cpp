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

    return true;
}

bool ModuleD3D12::cleanUp()
{
    return true;
}