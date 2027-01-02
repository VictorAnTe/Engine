#include "Globals.h"
#include "ModuleExercise7.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "ModuleRingBuffer.h"
#include "ModuleCamera.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleSampler.h"
#include "ReadData.h"
#include "ShaderCompiler.h"

#include <cmath>

namespace
{
    constexpr const char* MODEL_FILE = "Assets/Models/Duck/Duck.gltf";
    const float MODEL_SCALE = 0.01f; // Same scale as the root node of the Duck, as node transforms are ignored

    // HLSL sources, relative to the working directory (Engine/Game). Only used to reload the shaders
    constexpr const wchar_t* VERTEX_SHADER_FILE = L"../Source/Exercise7VS.hlsl";
    constexpr const wchar_t* PIXEL_SHADER_FILE = L"../Source/Exercise7PS.hlsl";

    const Vector3 LIGHT_DIRECTION = Vector3(-0.7f, -0.14f, -0.7f);
    const Vector3 AMBIENT_COLOUR = Vector3(0.1f);

    const float TRANSLATION_SPEED = 0.01f;
    const float ROTATION_SPEED = 1.0f;
    const float SCALE_SPEED = 0.001f;
    const float MIN_SCALE = 0.001f;
    const float MAX_SCALE = 100.0f;
    const float LIGHT_DIRECTION_SPEED = 0.01f;
    const float REFLECTANCE_SPEED = 0.005f;
    const float SHININESS_SPEED = 0.5f;
    const float MIN_SHININESS = 1.0f; // pow(0, 0) is not well defined in HLSL
    const float MAX_SHININESS = 256.0f;

    const float AXIS_LENGTH = 1.0f;
    const float AXIS_ARROW_SIZE = 0.1f;
    const float AXIS_LABEL_DISTANCE = 1.15f;
    const float AXIS_LABEL_SCALE = 0.7f;
    const Vector3 FOCUS_CENTER = Vector3(0.0f, 0.85f, 0.0f);
    const float FOCUS_RADIUS = 1.3f;

    // Same angle in the range [0, 360)
    float wrapDegrees(float degrees)
    {
        const float wrapped = std::fmod(degrees, 360.0f);
        return wrapped < 0.0f ? wrapped + 360.0f : wrapped;
    }
}

bool ModuleExercise7::init()
{
    if (!loadModel())
    {
        return false;
    }

    if (!createRootSignature())
    {
        return false;
    }

    const auto dataVS = DX::ReadData(L"Exercise7VS.cso");
    const auto dataPS = DX::ReadData(L"Exercise7PS.cso");

    if (!createPipelineState({ dataVS.data(), dataVS.size() }, { dataPS.data(), dataPS.size() }))
    {
        return false;
    }

    perFrame.L = LIGHT_DIRECTION;
    perFrame.Ac = AMBIENT_COLOUR;

    camera->setFocus(FOCUS_CENTER, FOCUS_RADIUS);

    const UINT textDescriptor = shaderDescriptors->allocateDescriptor();
    debugDraw = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue(),
        shaderDescriptors->getCPUHandle(textDescriptor),
        shaderDescriptors->getGPUHandle(textDescriptor));

    return true;
}

void ModuleExercise7::render()
{
    if (ImGui::GetCurrentContext())
    {
        drawWindow();
    }

    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = d3d12->getCurrentRTVHandle();
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = d3d12->getDSVHandle();
    commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, &dsvHandle);

    commandList->ClearRenderTargetView(rtvHandle, camera->getBackgroundColor(), 0, nullptr);
    commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    unsigned width, height;
    d3d12->getWindowSize(width, height);

    const Matrix& view = camera->getView();
    const Matrix& proj = camera->getProj();

    D3D12_VIEWPORT viewport{ 0.0f, 0.0f, float(width), float(height), 0.0f, 1.0f };
    D3D12_RECT scissor{ 0, 0, LONG(width), LONG(height) };

    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);

    if (showGizmo && ImGui::GetCurrentContext())
    {
        drawGizmo(view, proj, width, height);
    }

    drawModel(commandList, view * proj);

    if (showGrid)
    {
        dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
    }

    if (showAxis)
    {
        dd::axisTriad(ddConvert(Matrix::Identity), AXIS_ARROW_SIZE, AXIS_LENGTH);
        drawAxisLabels(view * proj, width, height);
    }

    debugDraw->record(commandList, width, height, view, proj);
}

bool ModuleExercise7::loadModel()
{
    if (!model.load(MODEL_FILE, resources, shaderDescriptors))
    {
        return false;
    }

    scale = Vector3(MODEL_SCALE);
    updateModelMatrix();

    return true;
}

bool ModuleExercise7::createRootSignature()
{
    CD3DX12_ROOT_PARAMETER rootParameters[5] = {};
    CD3DX12_DESCRIPTOR_RANGE tableRanges;
    CD3DX12_DESCRIPTOR_RANGE sampRange;

    tableRanges.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);
    sampRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, ModuleSampler::COUNT, 0);

    rootParameters[0].InitAsConstants((sizeof(Matrix) / sizeof(UINT32)), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
    rootParameters[1].InitAsConstantBufferView(1, 0, D3D12_SHADER_VISIBILITY_ALL);
    rootParameters[2].InitAsConstantBufferView(2, 0, D3D12_SHADER_VISIBILITY_ALL);
    rootParameters[3].InitAsDescriptorTable(1, &tableRanges, D3D12_SHADER_VISIBILITY_PIXEL);
    rootParameters[4].InitAsDescriptorTable(1, &sampRange, D3D12_SHADER_VISIBILITY_PIXEL);

    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.Init(_countof(rootParameters), rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
    {
        return false;
    }

    if (FAILED(d3d12->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
    {
        return false;
    }

    rootSignature->SetName(L"Exercise7 Root Signature");

    return true;
}

bool ModuleExercise7::createPipelineState(const D3D12_SHADER_BYTECODE& vertexShader, const D3D12_SHADER_BYTECODE& pixelShader)
{
    const D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature = rootSignature.Get();
    psoDesc.VS = vertexShader;
    psoDesc.PS = pixelShader;
    psoDesc.InputLayout = { inputLayout, _countof(inputLayout) };
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.NumRenderTargets = 1;
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.RasterizerState.FrontCounterClockwise = TRUE; // glTF front faces are counter-clockwise
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

    // Keep the current pipeline state if the new one cannot be created
    ComPtr<ID3D12PipelineState> newPipelineState;
    if (FAILED(d3d12->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&newPipelineState))))
    {
        return false;
    }

    newPipelineState->SetName(L"Exercise7 Pipeline State");
    pipelineState = newPipelineState;

    return true;
}

bool ModuleExercise7::reloadShaders()
{
    ComPtr<IDxcBlob> codeVS;
    if (!compileShader(VERTEX_SHADER_FILE, L"exercise7VS", L"vs_6_5", codeVS))
    {
        return false;
    }

    ComPtr<IDxcBlob> codePS;
    if (!compileShader(PIXEL_SHADER_FILE, L"exercise7PS", L"ps_6_5", codePS))
    {
        return false;
    }

    // The previous frames may still be using the current pipeline state
    d3d12->waitForGPU();

    return createPipelineState({ codeVS->GetBufferPointer(), codeVS->GetBufferSize() },
        { codePS->GetBufferPointer(), codePS->GetBufferSize() });
}

bool ModuleExercise7::bindPerFrame(ID3D12GraphicsCommandList* commandList) const
{
    PerFrame data = perFrame;
    data.L.Normalize();
    data.viewPos = camera->getPosition();

    void* cpuData = nullptr;
    D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = 0;
    if (!ringBuffer->allocBuffer(sizeof(PerFrame), cpuData, gpuAddress))
    {
        return false;
    }

    memcpy(cpuData, &data, sizeof(PerFrame));
    commandList->SetGraphicsRootConstantBufferView(2, gpuAddress);

    return true;
}

bool ModuleExercise7::bindPerInstance(ID3D12GraphicsCommandList* commandList, const BasicMaterial& material) const
{
    const Matrix& modelMatrix = model.getModelMatrix();

    PerInstance data;
    data.modelMat = modelMatrix.Transpose();
    data.normalMat = modelMatrix.Invert(); // Transpose of the normal matrix, which is the inverse transpose of the model matrix
    data.material = material.getPhongMaterial();

    void* cpuData = nullptr;
    D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = 0;
    if (!ringBuffer->allocBuffer(sizeof(PerInstance), cpuData, gpuAddress))
    {
        return false;
    }

    memcpy(cpuData, &data, sizeof(PerInstance));
    commandList->SetGraphicsRootConstantBufferView(1, gpuAddress);

    return true;
}

void ModuleExercise7::drawModel(ID3D12GraphicsCommandList* commandList, const Matrix& viewProj) const
{
    const Matrix mvp = (model.getModelMatrix() * viewProj).Transpose();

    BEGIN_EVENT(commandList, "Model Render Pass");

    commandList->SetPipelineState(pipelineState.Get());
    commandList->SetGraphicsRootSignature(rootSignature.Get());
    commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);
    commandList->SetGraphicsRootDescriptorTable(4, sampler->getGPUHandle(ModuleSampler::LINEAR_WRAP));
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    if (bindPerFrame(commandList))
    {
        for (const Mesh& mesh : model.getMeshes())
        {
            const BasicMaterial& material = model.getMaterial(mesh);

            if (!bindPerInstance(commandList, material))
            {
                break;
            }

            commandList->SetGraphicsRootDescriptorTable(3, shaderDescriptors->getGPUHandle(material.getColourTexSRV()));
            commandList->IASetVertexBuffers(0, 1, &mesh.getVertexBufferView());

            if (mesh.hasIndices())
            {
                commandList->IASetIndexBuffer(&mesh.getIndexBufferView());
                commandList->DrawIndexedInstanced(mesh.getNumIndices(), 1, 0, 0, 0);
            }
            else
            {
                commandList->DrawInstanced(mesh.getNumVertices(), 1, 0, 0);
            }
        }
    }

    END_EVENT(commandList);
}

void ModuleExercise7::updateModelMatrix()
{
    rotation = Vector3(wrapDegrees(rotation.x), wrapDegrees(rotation.y), wrapDegrees(rotation.z));

    Matrix matrix;
    ImGuizmo::RecomposeMatrixFromComponents(&translation.x, &rotation.x, &scale.x, &matrix._11);
    model.setModelMatrix(matrix);
}

void ModuleExercise7::drawWindow()
{
    if (ImGui::Begin("Geometry Viewer Options"))
    {
        ImGui::Text("FPS: %.1f (%.2f ms)", app->getFPS(), app->getAvgElapsedMs());

        ImGui::Separator();
        ImGui::Checkbox("Show grid", &showGrid);
        ImGui::Checkbox("Show axis", &showAxis);
        ImGui::Checkbox("Show gizmo", &showGizmo);

        ImGui::Separator();
        ImGui::Text("Model: %s", MODEL_FILE);
        drawTransformControls();
        drawLightControls();
        drawMaterialControls();

        ImGui::Separator();
        if (ImGui::Button("Reload shaders"))
        {
            const bool reloaded = reloadShaders();
            LOG("%s", reloaded ? "Shaders reloaded" : "Error reloading shaders, the previous ones are kept");
        }
    }
    ImGui::End();
}

void ModuleExercise7::drawTransformControls()
{
    bool changed = ImGui::DragFloat3("Translation", &translation.x, TRANSLATION_SPEED);
    changed |= ImGui::DragFloat3("Rotation", &rotation.x, ROTATION_SPEED);
    changed |= ImGui::DragFloat3("Scale", &scale.x, SCALE_SPEED, MIN_SCALE, MAX_SCALE, "%.3f", ImGuiSliderFlags_AlwaysClamp);

    if (changed)
    {
        updateModelMatrix();
    }

    if (ImGui::RadioButton("Translate", gizmoOperation == ImGuizmo::TRANSLATE))
    {
        gizmoOperation = ImGuizmo::TRANSLATE;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Rotate", gizmoOperation == ImGuizmo::ROTATE))
    {
        gizmoOperation = ImGuizmo::ROTATE;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Scale##gizmo", gizmoOperation == ImGuizmo::SCALE))
    {
        gizmoOperation = ImGuizmo::SCALE;
    }
}

void ModuleExercise7::drawLightControls()
{
    if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::DragFloat3("Light Direction", &perFrame.L.x, LIGHT_DIRECTION_SPEED, -1.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SameLine();
        if (ImGui::Button("Normalize"))
        {
            perFrame.L.Normalize();
        }

        ImGui::ColorEdit3("Light Colour", &perFrame.Lc.x);
        ImGui::ColorEdit3("Ambient Colour", &perFrame.Ac.x);
    }
}

void ModuleExercise7::drawMaterialControls()
{
    for (BasicMaterial& material : model.getMaterials())
    {
        ImGui::PushID(&material); // Materials can share the same name

        char header[128];
        snprintf(header, sizeof(header), "Material %ls", material.getName().c_str());

        if (ImGui::CollapsingHeader(header, ImGuiTreeNodeFlags_DefaultOpen))
        {
            PhongMaterialData phong = material.getPhongMaterial();
            bool useTexture = phong.hasDiffuseTex;

            ImGui::ColorEdit3("Diffuse Colour", &phong.diffuseColour.x);

            ImGui::BeginDisabled(!material.hasColourTex());
            ImGui::Checkbox("Use Texture", &useTexture);
            ImGui::EndDisabled();

            ImGui::DragFloat("Kd", &phong.Kd, REFLECTANCE_SPEED, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::DragFloat("Ks", &phong.Ks, REFLECTANCE_SPEED, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::DragFloat("shininess", &phong.shininess, SHININESS_SPEED, MIN_SHININESS, MAX_SHININESS, "%.3f", ImGuiSliderFlags_AlwaysClamp);

            phong.hasDiffuseTex = useTexture ? TRUE : FALSE;
            material.setPhongMaterial(phong);
        }

        ImGui::PopID();
    }
}

void ModuleExercise7::drawGizmo(const Matrix& view, const Matrix& proj, unsigned width, unsigned height)
{
    // The gizmo captures the mouse when hovered, so disable it while the camera controls are in use
    const ImGuiIO& io = ImGui::GetIO();
    const bool cameraInUse = io.KeyAlt || io.MouseDown[ImGuiMouseButton_Right] || io.MouseDown[ImGuiMouseButton_Middle];

    ImGuizmo::BeginFrame();
    ImGuizmo::Enable(ImGuizmo::IsUsing() || !cameraInUse);
    ImGuizmo::SetRect(0.0f, 0.0f, float(width), float(height));

    Matrix matrix = model.getModelMatrix();
    if (ImGuizmo::Manipulate(&view._11, &proj._11, gizmoOperation, ImGuizmo::WORLD, &matrix._11))
    {
        Vector3 newTranslation, newRotation, newScale;
        ImGuizmo::DecomposeMatrixToComponents(&matrix._11, &newTranslation.x, &newRotation.x, &newScale.x);

        // Update only the edited component, so the others keep the values shown in the window
        if (gizmoOperation == ImGuizmo::TRANSLATE)
        {
            translation = newTranslation;
        }
        else if (gizmoOperation == ImGuizmo::ROTATE)
        {
            rotation = newRotation;
        }
        else
        {
            scale = newScale;
            scale.Clamp(Vector3(MIN_SCALE), Vector3(MAX_SCALE));
        }

        updateModelMatrix();
    }
}

void ModuleExercise7::drawAxisLabels(const Matrix& viewProj, unsigned width, unsigned height) const
{
    struct AxisLabel
    {
        const char* text;
        Vector3 position;
    };

    const AxisLabel labels[] =
    {
        { "X", Vector3(AXIS_LABEL_DISTANCE, 0.0f, 0.0f) },
        { "Y", Vector3(0.0f, AXIS_LABEL_DISTANCE, 0.0f) },
        { "Z", Vector3(0.0f, 0.0f, AXIS_LABEL_DISTANCE) }
    };

    for (const AxisLabel& label : labels)
    {
        Vector4 clipPosition;
        Vector3::Transform(label.position, viewProj, clipPosition);

        if (clipPosition.w > 0.0f)
        {
            dd::projectedText(label.text, ddConvert(label.position), dd::colors::White, ddConvert(viewProj), 0, 0, int(width), int(height), AXIS_LABEL_SCALE);
        }
    }
}

bool ModuleExercise7::cleanUp()
{
    if (debugDraw || pipelineState || rootSignature)
    {
        d3d12->waitForGPU();
    }

    debugDraw.reset();
    pipelineState.Reset();
    rootSignature.Reset();
    model = Model(); // Release the GPU resources before the device

    return true;
}