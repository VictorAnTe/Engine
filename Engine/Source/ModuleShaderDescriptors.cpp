#include "Globals.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleD3D12.h"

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

    descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    return true;
}

UINT ModuleShaderDescriptors::createSRV(ID3D12Resource* resource)
{
    UINT index = allocateDescriptor();
    d3d12->getDevice()->CreateShaderResourceView(resource, nullptr, getCPUHandle(index));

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