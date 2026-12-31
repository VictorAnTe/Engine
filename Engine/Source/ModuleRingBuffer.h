#pragma once

#include "Module.h"

#include <array>

class ModuleD3D12;

class ModuleRingBuffer : public Module
{
    // Public methods
public:
    ModuleRingBuffer(ModuleD3D12* d3d12) : d3d12(d3d12) {}
    ~ModuleRingBuffer() override = default;

    bool init() override;
    bool cleanUp() override;

    void preRender() override;

    bool allocBuffer(size_t size, void*& cpuData, D3D12_GPU_VIRTUAL_ADDRESS& gpuAddress);

    // Private methods
private:
    bool createBuffer();
    bool mapBuffer();
    bool findFreeMemory(size_t size);
    void trackMemory(size_t size);

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;

    ComPtr<ID3D12Resource> buffer;
    uint8_t* mappedData = nullptr;

    size_t head = 0; // Start of the free memory
    size_t tail = 0; // End of the free memory
    size_t totalAllocatedMemory = 0;
    std::array<size_t, FRAMES_IN_FLIGHT> frameAllocatedMemory = {};
};