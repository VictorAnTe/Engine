#include "Globals.h"
#include "ModuleResources.h"
#include "ModuleD3D12.h"

bool ModuleResources::init()
{
    return true;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size)
{
    ComPtr<ID3D12Resource> buffer;

    D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
    CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);

    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer))))
    {
        return nullptr;
    }

    BYTE* mappedData = nullptr;
    CD3DX12_RANGE readRange(0, 0);

    if (FAILED(buffer->Map(0, &readRange, reinterpret_cast<void**>(&mappedData))))
    {
        return nullptr;
    }

    memcpy(mappedData, data, size);
    buffer->Unmap(0, nullptr);

    return buffer;
}

bool ModuleResources::cleanUp()
{
    return true;
}