#include "Globals.h"
#include "ModuleEditor.h"
#include "ModuleD3D12.h"
#include <shellapi.h>

bool ModuleEditor::init()
{
    imGuiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), hWnd);

    return true;
}

void ModuleEditor::preRender()
{
    imGuiPass->startFrame();

    drawMainMenu();

    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    if (showDemo)
    {
        ImGui::ShowDemoWindow(&showDemo);
    }
}

void ModuleEditor::drawMainMenu()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("Help"))
        {
            ImGui::MenuItem("Gui Demo", nullptr, &showDemo);

            if (ImGui::MenuItem("Documentation"))
            {
                ShellExecuteA(nullptr, "open", "https://github.com/VictorAnTe/Engine", nullptr, nullptr, SW_SHOWNORMAL);
            }

            if (ImGui::MenuItem("Report a bug"))
            {
                ShellExecuteA(nullptr, "open", "https://github.com/VictorAnTe/Engine/issues", nullptr, nullptr, SW_SHOWNORMAL);
            }

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void ModuleEditor::render()
{
    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
    ID3D12Resource* backBuffer = d3d12->getCurrentBackBuffer();

    commandList->Reset(d3d12->getCommandAllocator(), nullptr);

    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = d3d12->getCurrentRTVHandle();
    commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);

    imGuiPass->record(commandList);

    barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();

    ID3D12CommandList* commandLists[] = { commandList };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, commandLists);
}

bool ModuleEditor::cleanUp()
{
    if (imGuiPass)
    {
        d3d12->waitForGPU();
    }

    imGuiPass.reset();

    return true;
}