#include "Globals.h"
#include "ModuleResources.h"
#include "ModuleD3D12.h"

bool ModuleResources::init()
{
    ID3D12Device5* device = d3d12->getDevice();

    if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator))))
    {
        return false;
    }

    if (FAILED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList))))
    {
        return false;
    }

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

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size)
{
    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES defaultHeap(D3D12_HEAP_TYPE_DEFAULT);
    D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&buffer))))
    {
        return nullptr;
    }

    ComPtr<ID3D12Resource> stagingBuffer = createUploadBuffer(data, size);
    if (!stagingBuffer)
    {
        return nullptr;
    }

    if (FAILED(commandAllocator->Reset()))
    {
        return nullptr;
    }

    if (FAILED(commandList->Reset(commandAllocator.Get(), nullptr)))
    {
        return nullptr;
    }

    commandList->CopyResource(buffer.Get(), stagingBuffer.Get());

    if (FAILED(commandList->Close()))
    {
        return nullptr;
    }

    ID3D12CommandList* commandLists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(_countof(commandLists), commandLists);

    d3d12->waitForGPU();

    return buffer;
}

bool ModuleResources::cleanUp()
{
    commandList.Reset();
    commandAllocator.Reset();

    return true;
}