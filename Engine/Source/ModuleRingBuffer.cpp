#include "Globals.h"
#include "ModuleRingBuffer.h"
#include "ModuleD3D12.h"

namespace
{
    const size_t TOTAL_SIZE = 10 * 1024 * 1024; // 10 MB

    static_assert(TOTAL_SIZE% D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT == 0, "The size must be a multiple of the constant buffer alignment");
}

bool ModuleRingBuffer::init()
{
    if (!createBuffer())
    {
        return false;
    }

    if (!mapBuffer())
    {
        return false;
    }

    return true;
}

bool ModuleRingBuffer::createBuffer()
{
    const CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
    const CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(TOTAL_SIZE);

    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer))))
    {
        return false;
    }

    buffer->SetName(L"Ring Buffer");

    return true;
}

bool ModuleRingBuffer::mapBuffer()
{
    const CD3DX12_RANGE readRange(0, 0); // The CPU never reads from this buffer

    if (FAILED(buffer->Map(0, &readRange, reinterpret_cast<void**>(&mappedData))))
    {
        return false;
    }

    return true;
}

bool ModuleRingBuffer::cleanUp()
{
    if (buffer)
    {
        d3d12->waitForGPU(); // We need to wait until the last frame is read
    }

    mappedData = nullptr;
    buffer.Reset(); // Releasing the buffer also unmaps it

    return true;
}