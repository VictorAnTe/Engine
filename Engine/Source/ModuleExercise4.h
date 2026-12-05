#pragma once

#include "Module.h"
#include "DebugDrawPass.h"

class ModuleD3D12;
class ModuleResources;

class ModuleExercise4 : public Module
{
    // Public methods
public:
    ModuleExercise4(ModuleD3D12* d3d12, ModuleResources* resources) : d3d12(d3d12), resources(resources) {}
    ~ModuleExercise4() override = default;

    bool init() override;
    bool cleanUp() override;
    void render() override;

    // Private methods
private:
    bool createVertexBuffer();
    bool createRootSignature();
    bool createPipelineState();

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleResources* resources = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;

    std::unique_ptr<DebugDrawPass> debugDraw;
};