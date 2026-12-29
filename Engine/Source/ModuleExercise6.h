#pragma once

#include "Module.h"
#include "DebugDrawPass.h"
#include "Model.h"

#include "ImGuizmo.h"

class ModuleD3D12;
class ModuleResources;
class ModuleCamera;
class ModuleShaderDescriptors;
class ModuleSampler;

class ModuleExercise6 : public Module
{
    // Public methods
public:
    ModuleExercise6(ModuleD3D12* d3d12, ModuleResources* resources, ModuleCamera* camera, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* sampler)
        : d3d12(d3d12), resources(resources), camera(camera), shaderDescriptors(shaderDescriptors), sampler(sampler) {
    }
    ~ModuleExercise6() override = default;

    bool init() override;
    bool cleanUp() override;
    void render() override;

    // Private methods
private:
    bool loadModel();
    bool createRootSignature();
    bool createPipelineState(const D3D12_SHADER_BYTECODE& vertexShader, const D3D12_SHADER_BYTECODE& pixelShader);
    bool reloadShaders();
    void drawModel(ID3D12GraphicsCommandList* commandList, const Matrix& viewProj) const;
    void updateModelMatrix();
    void drawWindow();
    void drawTransformControls();
    void drawGizmo(const Matrix& view, const Matrix& proj, unsigned width, unsigned height);
    void drawAxisLabels(const Matrix& viewProj, unsigned width, unsigned height) const;

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleCamera* camera = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    ModuleSampler* sampler = nullptr;

    Model model;
    Vector3 translation = Vector3::Zero;
    Vector3 rotation = Vector3::Zero; // Euler angles in degrees
    Vector3 scale = Vector3::One;
    ImGuizmo::OPERATION gizmoOperation = ImGuizmo::TRANSLATE;

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;

    std::unique_ptr<DebugDrawPass> debugDraw;

    bool showGrid = true;
    bool showAxis = true;
};
