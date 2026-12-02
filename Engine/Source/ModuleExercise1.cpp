#include "Globals.h"
#include "ModuleExercise1.h"
#include "ModuleD3D12.h"

void ModuleExercise1::render()
{
    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
    ID3D12Resource* backBuffer = d3d12->getCurrentBackBuffer();

    commandList->Reset(d3d12->getCommandAllocator(), nullptr);

    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

    float clearColor[] = { 1.0f, 0.0f, 0.0f, 1.0f };
    commandList->ClearRenderTargetView(d3d12->getCurrentRTVHandle(), clearColor, 0, nullptr);

    barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();

    ID3D12CommandList* commandLists[] = { commandList };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, commandLists);

    d3d12->getSwapChain()->Present(1, 0);
}