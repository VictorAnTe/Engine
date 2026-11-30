#pragma once

#include "Module.h"

class ModuleD3D12 : public Module
{
public:
    ModuleD3D12() = default;
    ~ModuleD3D12() override = default;

    bool init() override;
    bool cleanUp() override;

private:
    // For future variables and functions
};