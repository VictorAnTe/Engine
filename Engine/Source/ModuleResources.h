#pragma once

#include "Module.h"

class ModuleD3D12;

class ModuleResources : public Module
{
public:
    ModuleResources(ModuleD3D12* d3d12) : d3d12(d3d12) {}
    ~ModuleResources() override = default;

    bool init() override;
    bool cleanUp() override;

private:
    ModuleD3D12* d3d12 = nullptr;
};