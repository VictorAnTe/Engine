#pragma once

#include "Module.h"

class ModuleD3D12;

class ModuleSampler : public Module
{
    // Public types
public:
    enum Type
    {
        LINEAR_WRAP = 0,
        LINEAR_CLAMP,
        POINT_WRAP,
        POINT_CLAMP,
        COUNT
    };

    // Public methods
public:
    ModuleSampler(ModuleD3D12* d3d12) : d3d12(d3d12) {}
    ~ModuleSampler() override = default;

    bool init() override;
    bool cleanUp() override;

    D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(Type type) const;
    D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(Type type) const;
    ID3D12DescriptorHeap* getHeap() const { return samplerHeap.Get(); }

    // Private methods
private:
    void createDefaultSamplers();

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;

    ComPtr<ID3D12DescriptorHeap> samplerHeap;
    UINT samplerDescriptorSize = 0;
};