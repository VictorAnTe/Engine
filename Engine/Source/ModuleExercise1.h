#pragma once

#include "Module.h"

class ModuleD3D12;

class ModuleExercise1 : public Module
{
// Public methods
public:
    ModuleExercise1(ModuleD3D12* d3d12) : d3d12(d3d12) {}
    ~ModuleExercise1() override = default;

    void render() override;

// Private variables
private:
    ModuleD3D12* d3d12 = nullptr;
};