#include "Globals.h"
#include "ModuleEditor.h"
#include "ModuleD3D12.h"
#include "Application.h"
#include <shellapi.h>

bool ModuleEditor::init()
{
    imGuiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), hWnd);

    LOG("ImGui %s initialized", IMGUI_VERSION);

    return true;
}

void ModuleEditor::preRender()
{
    imGuiPass->startFrame();

    drawMainMenu();

    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    drawConsole();
    drawConfiguration();

    if (showDemo)
    {
        ImGui::ShowDemoWindow(&showDemo);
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

void ModuleEditor::postRender()
{
    if (windowChanged)
    {
        applyWindowOptions();
        windowChanged = false;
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

void ModuleEditor::drawConsole()
{
    if (ImGui::Begin("Console"))
    {
        for (const std::string& line : getLogLines())
        {
            ImGui::TextUnformatted(line.c_str());
        }

        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        {
            ImGui::SetScrollHereY(1.0f);
        }
    }
    ImGui::End();
}

void ModuleEditor::drawConfiguration()
{
    if (fpsLog.size() == HISTORY_SIZE)
    {
        fpsLog.erase(fpsLog.begin());
        msLog.erase(msLog.begin());
    }

    fpsLog.push_back(app->getFPS());
    msLog.push_back(float(app->getElapsedMilis()));

    if (ImGui::Begin("Configuration"))
    {
        if (ImGui::CollapsingHeader("Application"))
        {
            char title[25];

            sprintf_s(title, 25, "Framerate %.1f", fpsLog.back());
            ImGui::PlotHistogram("##framerate", fpsLog.data(), int(fpsLog.size()), 0, title, 0.0f, 100.0f, ImVec2(310, 100));

            sprintf_s(title, 25, "Milliseconds %.1f", msLog.back());
            ImGui::PlotHistogram("##milliseconds", msLog.data(), int(msLog.size()), 0, title, 0.0f, 40.0f, ImVec2(310, 100));
        }

        drawWindowOptions();
    }
    ImGui::End();
}

void ModuleEditor::drawWindowOptions()
{
    if (ImGui::CollapsingHeader("Window"))
    {
        if (!fullscreen)
        {
            unsigned width, height;
            d3d12->getWindowSize(width, height);
            windowWidth = int(width);
            windowHeight = int(height);
        }

        MONITORINFOEXA monitor = {};
        monitor.cbSize = sizeof(monitor);
        GetMonitorInfoA(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &monitor);

        ImGui::BeginDisabled(fullscreen || IsZoomed(hWnd));
        if (ImGui::SliderInt("Width", &windowWidth, 640, monitor.rcWork.right - monitor.rcWork.left))
        {
            windowChanged = true;
        }
        if (ImGui::SliderInt("Height", &windowHeight, 480, monitor.rcWork.bottom - monitor.rcWork.top))
        {
            windowChanged = true;
        }
        ImGui::EndDisabled();

        DEVMODEA devMode = {};
        devMode.dmSize = sizeof(devMode);
        EnumDisplaySettingsA(monitor.szDevice, ENUM_CURRENT_SETTINGS, &devMode);
        ImGui::Text("Refresh rate: %u", unsigned(devMode.dmDisplayFrequency));

        if (ImGui::Checkbox("Fullscreen", &fullscreen))
        {
            windowChanged = true;
        }

        ImGui::SameLine();

        ImGui::BeginDisabled(fullscreen);
        if (ImGui::Checkbox("Resizable", &resizable))
        {
            windowChanged = true;
        }
        ImGui::EndDisabled();
    }
}

void ModuleEditor::applyWindowOptions()
{
    LONG_PTR style = GetWindowLongPtr(hWnd, GWL_STYLE);
    bool wasFullscreen = (style & WS_POPUP) != 0;

    if (fullscreen)
    {
        GetWindowPlacement(hWnd, &windowPlacement);

        MONITORINFO monitor = {};
        monitor.cbSize = sizeof(monitor);
        GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &monitor);

        SetWindowLongPtr(hWnd, GWL_STYLE, (style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
        SetWindowPos(hWnd, nullptr, monitor.rcMonitor.left, monitor.rcMonitor.top, monitor.rcMonitor.right - monitor.rcMonitor.left, monitor.rcMonitor.bottom - monitor.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE);
        return;
    }

    style = (style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW;
    if (!resizable)
    {
        style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }
    SetWindowLongPtr(hWnd, GWL_STYLE, style);

    if (wasFullscreen)
    {
        SetWindowPlacement(hWnd, &windowPlacement);
        SetWindowPos(hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE);
        return;
    }

    RECT rect = { 0, 0, windowWidth, windowHeight };
    AdjustWindowRect(&rect, DWORD(style), FALSE);

    RECT current;
    GetWindowRect(hWnd, &current);
    OffsetRect(&rect, current.left - rect.left, current.top - rect.top);

    SetWindowPos(hWnd, nullptr, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE);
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