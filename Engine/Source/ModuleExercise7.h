#pragma once

#include "Module.h"
#include "DebugDrawPass.h"

class ModuleD3D12;
class ModuleResources;
class ModuleRingBuffer;
class ModuleCamera;
class ModuleShaderDescriptors;
class ModuleSampler;

class ModuleExercise7 : public Module
{
    // Public methods
public:
    ModuleExercise7(ModuleD3D12* d3d12, ModuleResources* resources, ModuleRingBuffer* ringBuffer, ModuleCamera* camera, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* sampler)
        : d3d12(d3d12), resources(resources), ringBuffer(ringBuffer), camera(camera), shaderDescriptors(shaderDescriptors), sampler(sampler) {
    }
    ~ModuleExercise7() override = default;

    bool init() override;
    bool cleanUp() override;
    void render() override;

    // Private methods
private:
    bool createRootSignature();
    bool createPipelineState(const D3D12_SHADER_BYTECODE& vertexShader, const D3D12_SHADER_BYTECODE& pixelShader);
    void drawWindow();
    void drawAxisLabels(const Matrix& viewProj, unsigned width, unsigned height) const;

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleRingBuffer* ringBuffer = nullptr;
    ModuleCamera* camera = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    ModuleSampler* sampler = nullptr;

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;

    std::unique_ptr<DebugDrawPass> debugDraw;

    bool showGrid = true;
    bool showAxis = true;
};