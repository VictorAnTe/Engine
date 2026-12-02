#pragma once

#include "Module.h"

class ModuleResources;

class ModuleExercise2 : public Module
{
public:
    ModuleExercise2(ModuleResources* resources) : resources(resources) {}
    ~ModuleExercise2() override = default;

    bool init() override;
    bool cleanUp() override;

private:
    ModuleResources* resources = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    ComPtr<ID3D12Resource> indexBuffer;
};