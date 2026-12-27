#include "Globals.h"
#include "ModuleExercise5.h"
#include "Application.h"
#include "ModuleResources.h"
#include "ModuleD3D12.h"
#include "ModuleCamera.h"
#include "ModuleShaderDescriptors.h"
#include "ReadData.h"

namespace
{
    constexpr const char* TEXTURE_FILE = "Assets/Textures/dog.dds";

    const float AXIS_LENGTH = 1.0f;
    const float AXIS_ARROW_SIZE = 0.1f;
    const float AXIS_LABEL_DISTANCE = 1.15f;
    const float AXIS_LABEL_SCALE = 0.7f;

    struct Vertex
    {
        Vector3 position;
        Vector2 uv;
    };
}

bool ModuleExercise5::init()
{
    if (!createVertexBuffer())
    {
        return false;
    }

    if (!createTexture())
    {
        return false;
    }

    if (!createRootSignature())
    {
        return false;
    }

    if (!createPipelineState())
    {
        return false;
    }

    camera->setFocus(Vector3::Zero, Vector2(1.0f, 1.0f).Length());

    const UINT textDescriptor = shaderDescriptors->allocateDescriptor();
    debugDraw = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue(),
        shaderDescriptors->getCPUHandle(textDescriptor),
        shaderDescriptors->getGPUHandle(textDescriptor));

    return true;
}

void ModuleExercise5::render()
{
    if (ImGui::GetCurrentContext())
    {
        drawWindow();
    }

    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
    ID3D12Resource* backBuffer = d3d12->getCurrentBackBuffer();

    commandList->Reset(d3d12->getCommandAllocator(), pipelineState.Get());

    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = d3d12->getCurrentRTVHandle();
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = d3d12->getDSVHandle();
    commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, &dsvHandle);

    commandList->ClearRenderTargetView(rtvHandle, camera->getBackgroundColor(), 0, nullptr);
    commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    unsigned width, height;
    d3d12->getWindowSize(width, height);

    Matrix model = Matrix::Identity;
    const Matrix& view = camera->getView();
    const Matrix& proj = camera->getProj();

    Matrix mvp = (model * view * proj).Transpose();

    D3D12_VIEWPORT viewport{ 0.0f, 0.0f, float(width), float(height), 0.0f, 1.0f };
    D3D12_RECT scissor{ 0, 0, LONG(width), LONG(height) };

    ID3D12DescriptorHeap* descriptorHeaps[] = { shaderDescriptors->getHeap(), sampler->getHeap() };

    commandList->SetGraphicsRootSignature(rootSignature.Get());
    commandList->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);
    commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);
    commandList->SetGraphicsRootDescriptorTable(1, shaderDescriptors->getGPUHandle(textureSRV));
    commandList->SetGraphicsRootDescriptorTable(2, sampler->getGPUHandle(samplerType));
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->DrawInstanced(6, 1, 0, 0);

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

    barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();

    ID3D12CommandList* commandLists[] = { commandList };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, commandLists);
}

bool ModuleExercise5::createVertexBuffer()
{
    const Vertex vertices[6] =
    {
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(-1.0f,  1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },
        { Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f,  1.2f) }
    };

    vertexBuffer = resources->createDefaultBuffer(vertices, sizeof(vertices), L"Exercise5 Vertex Buffer");
    if (!vertexBuffer)
    {
        return false;
    }

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = sizeof(vertices);
    vertexBufferView.StrideInBytes = sizeof(Vertex);

    return true;
}

bool ModuleExercise5::createTexture()
{
    texture = resources->createTextureFromFile(TEXTURE_FILE);
    if (!texture)
    {
        return false;
    }

    textureSRV = shaderDescriptors->createSRV(texture.Get());
    textureDesc = texture->GetDesc();

    return true;
}

bool ModuleExercise5::createRootSignature()
{
    CD3DX12_DESCRIPTOR_RANGE srvRange;
    srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);

    CD3DX12_DESCRIPTOR_RANGE samplerRange;
    samplerRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0);

    CD3DX12_ROOT_PARAMETER rootParameters[3];
    rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
    rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
    rootParameters[2].InitAsDescriptorTable(1, &samplerRange, D3D12_SHADER_VISIBILITY_PIXEL);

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

    return true;
}

bool ModuleExercise5::createPipelineState()
{
    auto dataVS = DX::ReadData(L"Exercise5VS.cso");
    auto dataPS = DX::ReadData(L"Exercise5PS.cso");

    const D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature = rootSignature.Get();
    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };
    psoDesc.InputLayout = { inputLayout, _countof(inputLayout) };
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.NumRenderTargets = 1;
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

    if (FAILED(d3d12->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pipelineState))))
    {
        return false;
    }

    return true;
}

void ModuleExercise5::drawWindow()
{
    if (ImGui::Begin("Texture Viewer"))
    {
        ImGui::Text("FPS: %.1f (%.2f ms)", app->getFPS(), app->getAvgElapsedMs());

        ImGui::Separator();
        ImGui::Checkbox("Show grid", &showGrid);
        ImGui::Checkbox("Show axis", &showAxis);

        ImGui::Separator();
        const char* const samplerNames[ModuleSampler::COUNT] = { "Wrap + Bilinear", "Clamp + Bilinear", "Wrap + Point", "Clamp + Point" };
        int currentSampler = samplerType;
        if (ImGui::Combo("Sampler", &currentSampler, samplerNames, ModuleSampler::COUNT))
        {
            samplerType = ModuleSampler::Type(currentSampler);
        }

        ImGui::Separator();
        ImGui::Text("Texture: %s", TEXTURE_FILE);
        ImGui::Text("Size: %llu x %u", textureDesc.Width, textureDesc.Height);
        ImGui::Text("Mip levels: %u", unsigned(textureDesc.MipLevels));
    }
    ImGui::End();
}

void ModuleExercise5::drawAxisLabels(const Matrix& viewProj, unsigned width, unsigned height) const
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

bool ModuleExercise5::cleanUp()
{
    if (debugDraw || pipelineState || rootSignature || texture || vertexBuffer)
    {
        d3d12->waitForGPU();
    }

    debugDraw.reset();
    pipelineState.Reset();
    rootSignature.Reset();
    texture.Reset();
    vertexBuffer.Reset();

    return true;
}