#include "Globals.h"
#include "ModuleExercise7.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "ModuleCamera.h"
#include "ModuleShaderDescriptors.h"

namespace
{
    const float AXIS_LENGTH = 1.0f;
    const float AXIS_ARROW_SIZE = 0.1f;
    const float AXIS_LABEL_DISTANCE = 1.15f;
    const float AXIS_LABEL_SCALE = 0.7f;
    const Vector3 FOCUS_CENTER = Vector3(0.0f, 0.85f, 0.0f);
    const float FOCUS_RADIUS = 1.3f;
}

bool ModuleExercise7::init()
{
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

void ModuleExercise7::drawWindow()
{
    if (ImGui::Begin("Geometry Viewer Options"))
    {
        ImGui::Text("FPS: %.1f (%.2f ms)", app->getFPS(), app->getAvgElapsedMs());

        ImGui::Separator();
        ImGui::Checkbox("Show grid", &showGrid);
        ImGui::Checkbox("Show axis", &showAxis);
    }
    ImGui::End();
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
    if (debugDraw)
    {
        d3d12->waitForGPU();
    }

    debugDraw.reset();

    return true;
}