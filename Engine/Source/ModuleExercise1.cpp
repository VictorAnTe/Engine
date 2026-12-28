#include "Globals.h"
#include "ModuleExercise1.h"
#include "ModuleD3D12.h"

void ModuleExercise1::render()
{
    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

    const float clearColor[] = { 1.0f, 0.0f, 0.0f, 1.0f };
    commandList->ClearRenderTargetView(d3d12->getCurrentRTVHandle(), clearColor, 0, nullptr);
}