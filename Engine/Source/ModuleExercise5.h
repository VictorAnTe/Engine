#pragma once

#include "Module.h"

class ModuleD3D12;
class ModuleResources;

class ModuleExercise5 : public Module
{
// Public methods
public:
    ModuleExercise5(ModuleD3D12* d3d12, ModuleResources* resources) : d3d12(d3d12), resources(resources) {}
    ~ModuleExercise5() override = default;

// Private variables
private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
};