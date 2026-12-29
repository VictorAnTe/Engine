#pragma once

#include "Module.h"

class ModuleD3D12;
class ModuleSampler;

class ModuleShaderDescriptors : public Module
{
    // Public methods
public:
    ModuleShaderDescriptors(ModuleD3D12* d3d12, ModuleSampler* sampler) : d3d12(d3d12), sampler(sampler) {}
    ~ModuleShaderDescriptors() override = default;

    bool init() override;
    bool cleanUp() override;

    void preRender() override;

    UINT createSRV(ID3D12Resource* resource);
    UINT createNullTexture2DSRV();
    UINT allocateDescriptor();
    void reset();

    D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(UINT index) const;
    D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(UINT index) const;
    ID3D12DescriptorHeap* getHeap() const { return descriptorHeap.Get(); }

    // Private variables
private:
    enum { MAX_DESCRIPTORS = 256 };

    ModuleD3D12* d3d12 = nullptr;
    ModuleSampler* sampler = nullptr;

    ComPtr<ID3D12DescriptorHeap> descriptorHeap;
    UINT descriptorSize = 0;
    UINT nextFreeSlot = 0;
};