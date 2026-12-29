#include "Globals.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleD3D12.h"
#include "ModuleSampler.h"

bool ModuleShaderDescriptors::init()
{
    ID3D12Device5* device = d3d12->getDevice();

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.NumDescriptors = MAX_DESCRIPTORS;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&descriptorHeap))))
    {
        return false;
    }

    descriptorHeap->SetName(L"Shader Descriptor Heap");
    descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    return true;
}

void ModuleShaderDescriptors::preRender()
{
    // Bind both heaps in the same call because each call replaces the heaps of the previous one
    ID3D12DescriptorHeap* descriptorHeaps[] = { descriptorHeap.Get(), sampler->getHeap() };
    d3d12->getCommandList()->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);
}

UINT ModuleShaderDescriptors::createSRV(ID3D12Resource* resource)
{
    UINT index = allocateDescriptor();
    d3d12->getDevice()->CreateShaderResourceView(resource, nullptr, getCPUHandle(index));

    return index;
}

UINT ModuleShaderDescriptors::createNullTexture2DSRV()
{
    UINT index = allocateDescriptor();

    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // Standard format
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;
    srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;

    d3d12->getDevice()->CreateShaderResourceView(nullptr, &srvDesc, getCPUHandle(index));

    return index;
}

UINT ModuleShaderDescriptors::allocateDescriptor()
{
    assert(nextFreeSlot < MAX_DESCRIPTORS);

    return nextFreeSlot++;
}

void ModuleShaderDescriptors::reset()
{
    nextFreeSlot = 0;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getCPUHandle(UINT index) const
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(descriptorHeap->GetCPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getGPUHandle(UINT index) const
{
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(descriptorHeap->GetGPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

bool ModuleShaderDescriptors::cleanUp()
{
    descriptorHeap.Reset();

    return true;
}