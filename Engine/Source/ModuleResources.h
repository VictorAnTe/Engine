#pragma once

#include "Module.h"

class ModuleD3D12;

class ModuleResources : public Module
{
// Public methods
public:
    ModuleResources(ModuleD3D12* d3d12) : d3d12(d3d12) {}
    ~ModuleResources() override = default;

    bool init() override;
    bool cleanUp() override;

    ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size);
    ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size);

// Private variables
private:
    ModuleD3D12* d3d12 = nullptr;

    ComPtr<ID3D12CommandAllocator> commandAllocator;
    ComPtr<ID3D12GraphicsCommandList> commandList;
};