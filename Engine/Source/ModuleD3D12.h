#pragma once

#include "Module.h"

class ModuleD3D12 : public Module
{
// Public methods
public:
    ModuleD3D12() = default;
    ~ModuleD3D12() override = default;

    bool init() override;
    bool cleanUp() override;

// Private methods
private:
    bool createFactory();
    bool createAdapter();

// Private variables
private:
    ComPtr<IDXGIFactory6> factory;
    ComPtr<IDXGIAdapter4> adapter;
};