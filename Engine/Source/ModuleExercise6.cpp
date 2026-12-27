#include "Globals.h"
#include "ModuleExercise6.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "ModuleCamera.h"
#include "ModuleShaderDescriptors.h"

namespace
{
    constexpr const char* MODEL_FILE = "Assets/Models/Duck/Duck.gltf";

    const float AXIS_LENGTH = 1.0f;
    const float AXIS_ARROW_SIZE = 0.1f;
    const float AXIS_LABEL_DISTANCE = 1.15f;
    const float AXIS_LABEL_SCALE = 0.7f;
    const float FOCUS_RADIUS = 1.0f;
}

bool ModuleExercise6::init()
{
    if (!loadModel())
    {
        return false;
    }

    camera->setFocus(Vector3::Zero, FOCUS_RADIUS);

    const UINT textDescriptor = shaderDescriptors->allocateDescriptor();
    debugDraw = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue(),
        shaderDescriptors->getCPUHandle(textDescriptor),
        shaderDescriptors->getGPUHandle(textDescriptor));

    return true;
}

void ModuleExercise6::render()
{
    if (ImGui::GetCurrentContext())
    {
        drawWindow();
    }

    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
    ID3D12Resource* backBuffer = d3d12->getCurrentBackBuffer();

    commandList->Reset(d3d12->getCommandAllocator(), nullptr);

    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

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

    ID3D12DescriptorHeap* descriptorHeaps[] = { shaderDescriptors->getHeap() };

    commandList->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);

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

bool ModuleExercise6::loadModel()
{
    return model.load(MODEL_FILE, resources, shaderDescriptors);
}

void ModuleExercise6::drawWindow()
{
    if (ImGui::Begin("Geometry Viewer"))
    {
        ImGui::Text("FPS: %.1f (%.2f ms)", app->getFPS(), app->getAvgElapsedMs());

        ImGui::Separator();
        ImGui::Checkbox("Show grid", &showGrid);
        ImGui::Checkbox("Show axis", &showAxis);
    }
    ImGui::End();
}

void ModuleExercise6::drawAxisLabels(const Matrix& viewProj, unsigned width, unsigned height) const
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

bool ModuleExercise6::cleanUp()
{
    if (debugDraw)
    {
        d3d12->waitForGPU();
    }

    debugDraw.reset();
    model = Model(); // Release the GPU resources before the device

    return true;
}
