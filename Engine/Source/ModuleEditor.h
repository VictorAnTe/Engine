#pragma once

#include "Module.h"

class ModuleD3D12;

class ModuleEditor : public Module
{
public:
    ModuleEditor(ModuleD3D12* d3d12, HWND hWnd) : d3d12(d3d12), hWnd(hWnd) {}
    ~ModuleEditor() override = default;

private:
    ModuleD3D12* d3d12 = nullptr;
    HWND hWnd = nullptr;
};