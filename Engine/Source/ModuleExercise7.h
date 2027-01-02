#pragma once

#include "Module.h"
#include "DebugDrawPass.h"
#include "Model.h"

#include "ImGuizmo.h"

class ModuleD3D12;
class ModuleResources;
class ModuleRingBuffer;
class ModuleCamera;
class ModuleShaderDescriptors;
class ModuleSampler;

class ModuleExercise7 : public Module
{
    // Private types
private:
    struct PerInstance
    {
        Matrix modelMat;
        Matrix normalMat;
        PhongMaterialData material;
    };

    struct PerFrame
    {
        Vector3 L = Vector3::UnitX;
        float pad0;
        Vector3 Lc = Vector3::One;
        float pad1;
        Vector3 Ac = Vector3::Zero;
        float pad2;
        Vector3 viewPos = Vector3::Zero;
        float pad3;
    };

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
    bool loadModel();
    bool createRootSignature();
    bool createPipelineState(const D3D12_SHADER_BYTECODE& vertexShader, const D3D12_SHADER_BYTECODE& pixelShader);
    bool reloadShaders();
    bool bindPerFrame(ID3D12GraphicsCommandList* commandList) const;
    bool bindPerInstance(ID3D12GraphicsCommandList* commandList, const BasicMaterial& material) const;
    void drawModel(ID3D12GraphicsCommandList* commandList, const Matrix& viewProj) const;
    void updateModelMatrix();
    void drawWindow();
    void drawTransformControls();
    void drawLightControls();
    void drawMaterialControls();
    void drawGizmo(const Matrix& view, const Matrix& proj, unsigned width, unsigned height);
    void drawAxisLabels(const Matrix& viewProj, unsigned width, unsigned height) const;

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleRingBuffer* ringBuffer = nullptr;
    ModuleCamera* camera = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    ModuleSampler* sampler = nullptr;

    Model model;
    Vector3 translation = Vector3::Zero;
    Vector3 rotation = Vector3::Zero; // Euler angles in degrees
    Vector3 scale = Vector3::One;
    ImGuizmo::OPERATION gizmoOperation = ImGuizmo::TRANSLATE;

    PerFrame perFrame;

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;

    std::unique_ptr<DebugDrawPass> debugDraw;

    bool showGrid = true;
    bool showAxis = true;
    bool showGizmo = true;
};