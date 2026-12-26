#pragma once

#include "Module.h"
#include "DebugDrawPass.h"
#include "ModuleSampler.h"

class ModuleD3D12;
class ModuleResources;
class ModuleCamera;
class ModuleShaderDescriptors;

class ModuleExercise5 : public Module
{
    // Public methods
public:
    ModuleExercise5(ModuleD3D12* d3d12, ModuleResources* resources, ModuleCamera* camera, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* sampler)
        : d3d12(d3d12), resources(resources), camera(camera), shaderDescriptors(shaderDescriptors), sampler(sampler) {
    }
    ~ModuleExercise5() override = default;

    bool init() override;
    bool cleanUp() override;
    void render() override;

    // Private methods
private:
    bool createVertexBuffer();
    bool createTexture();
    bool createRootSignature();
    bool createPipelineState();
    void drawWindow();
    void drawAxisLabels(const Matrix& viewProj, unsigned width, unsigned height) const;

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleCamera* camera = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    ModuleSampler* sampler = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
    ComPtr<ID3D12Resource> texture;
    UINT textureSRV = 0;
    D3D12_RESOURCE_DESC textureDesc = {};
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;

    std::unique_ptr<DebugDrawPass> debugDraw;

    bool showGrid = true;
    bool showAxis = true;
    ModuleSampler::Type samplerType = ModuleSampler::LINEAR_WRAP;
};