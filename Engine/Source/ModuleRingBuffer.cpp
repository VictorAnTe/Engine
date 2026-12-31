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

void ModuleRingBuffer::preRender()
{
    // ModuleD3D12::preRender has already waited for the last frame that used this back buffer
    size_t& frameMemory = frameAllocatedMemory[d3d12->getCurrentBackBufferIndex()];

    tail = (tail + frameMemory) % TOTAL_SIZE;
    totalAllocatedMemory -= frameMemory;
    frameMemory = 0;
}

bool ModuleRingBuffer::allocBuffer(size_t size, void*& cpuData, D3D12_GPU_VIRTUAL_ADDRESS& gpuAddress)
{
    const size_t alignedSize = alignUp(size, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);

    if (!findFreeMemory(alignedSize))
    {
        LOG("Ring buffer out of memory: %zu bytes requested, %zu of %zu in use", alignedSize, totalAllocatedMemory, TOTAL_SIZE);
        return false;
    }

    cpuData = mappedData + head;
    gpuAddress = buffer->GetGPUVirtualAddress() + head;

    trackMemory(alignedSize);
    head = (head + alignedSize) % TOTAL_SIZE;

    return true;
}

// Leaves head at the start of a free block of the given size
bool ModuleRingBuffer::findFreeMemory(size_t size)
{
    if (tail > head)
    {
        return size <= tail - head;
    }

    if (tail < head)
    {
        if (size <= TOTAL_SIZE - head)
        {
            return true;
        }

        // Discard the end of the buffer, counting it as memory of this frame so it is reclaimed, and retry from the start
        trackMemory(TOTAL_SIZE - head);
        head = 0;

        return findFreeMemory(size);
    }

    // When Tail == head the buffer is either full or empty
    if (totalAllocatedMemory == TOTAL_SIZE)
    {
        return false;
    }

    // If we arrive here everything is free. Tail has to move with head, or the memory before it would look like the only free one
    head = 0;
    tail = 0;

    return size <= TOTAL_SIZE;
}

void ModuleRingBuffer::trackMemory(size_t size)
{
    frameAllocatedMemory[d3d12->getCurrentBackBufferIndex()] += size;
    totalAllocatedMemory += size;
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