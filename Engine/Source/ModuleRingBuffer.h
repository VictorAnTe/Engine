#pragma once

#include "Module.h"

class ModuleD3D12;

class ModuleRingBuffer : public Module
{
    // Public methods
public:
    ModuleRingBuffer(ModuleD3D12* d3d12) : d3d12(d3d12) {}
    ~ModuleRingBuffer() override = default;

    bool init() override;
    bool cleanUp() override;

    // Private methods
private:
    bool createBuffer();
    bool mapBuffer();

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;

    ComPtr<ID3D12Resource> buffer;
    uint8_t* mappedData = nullptr;
};