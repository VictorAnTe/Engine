#include "Globals.h"
#include "ModuleEditor.h"
#include "ModuleD3D12.h"
#include "ModuleCamera.h"
#include "Application.h"
#include "DirectXTex.h"
#include <shellapi.h>

#include <algorithm>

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

    if (showControls)
    {
        drawControls();
    }

    if (showAbout)
    {
        drawAbout();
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

    if (pendingUrl != nullptr)
    {
        const char* url = pendingUrl;
        pendingUrl = nullptr;
        ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL);
    }
}

void ModuleEditor::drawMainMenu()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("Help"))
        {
            ImGui::MenuItem("Gui Demo", nullptr, &showDemo);
            ImGui::MenuItem("Controls", nullptr, &showControls);

            if (ImGui::MenuItem("Documentation"))
            {
                pendingUrl = "https://github.com/VictorAnTe/Engine";
            }

            if (ImGui::MenuItem("Report a bug"))
            {
                pendingUrl = "https://github.com/VictorAnTe/Engine/issues";
            }

            ImGui::Separator();
            ImGui::MenuItem("About", nullptr, &showAbout);

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void ModuleEditor::drawConsole() const
{
    if (ImGui::Begin("Console"))
    {
        const std::vector<std::string>& lines = getLogLines();

        ImGuiListClipper clipper;
        clipper.Begin(int(lines.size()));
        while (clipper.Step())
        {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
            {
                ImGui::TextUnformatted(lines[i].c_str());
            }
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
    const size_t latest = historyIndex;

    fpsLog[latest] = app->getFPS();
    msLog[latest] = float(app->getElapsedMilis());

    historyIndex = (historyIndex + 1) % HISTORY_SIZE;
    historyCount = std::min(historyCount + 1, size_t(HISTORY_SIZE));

    const int count = int(historyCount);
    const int offset = historyCount == HISTORY_SIZE ? int(historyIndex) : 0;

    if (ImGui::Begin("Configuration"))
    {
        if (ImGui::CollapsingHeader("Application"))
        {
            char title[25];

            sprintf_s(title, 25, "Framerate %.1f", fpsLog[latest]);
            ImGui::PlotHistogram("##framerate", fpsLog.data(), count, offset, title, 0.0f, 100.0f, ImVec2(310, 100));

            sprintf_s(title, 25, "Milliseconds %.1f", msLog[latest]);
            ImGui::PlotHistogram("##milliseconds", msLog.data(), count, offset, title, 0.0f, 40.0f, ImVec2(310, 100));
        }

        drawWindowOptions();
        drawCameraOptions();
        drawHardwareInfo();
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

void ModuleEditor::drawCameraOptions()
{
    if (ImGui::CollapsingHeader("Camera"))
    {
        Vector3 position = camera->getPosition();
        if (ImGui::DragFloat3("Position", &position.x, 0.1f))
        {
            camera->setPosition(position);
        }

        ImGui::Separator();

        float verticalFOV = camera->getVerticalFOV();
        if (ImGui::SliderAngle("Vertical FOV", &verticalFOV, 1.0f, 179.0f))
        {
            camera->setVerticalFOV(verticalFOV);
        }

        float horizontalFOV = camera->getHorizontalFOV();
        if (ImGui::SliderAngle("Horizontal FOV", &horizontalFOV, 1.0f, 179.0f))
        {
            camera->setHorizontalFOV(horizontalFOV);
        }

        ImGui::Text("Aspect ratio: %.3f", camera->getAspectRatio());

        float nearPlane = camera->getNearPlane();
        float farPlane = camera->getFarPlane();
        if (ImGui::DragFloat("Near plane", &nearPlane, 0.01f, 0.01f, farPlane, "%.2f"))
        {
            camera->setPlaneDistances(nearPlane, farPlane);
        }
        if (ImGui::DragFloat("Far plane", &farPlane, 1.0f, nearPlane, 10000.0f, "%.1f"))
        {
            camera->setPlaneDistances(nearPlane, farPlane);
        }

        ImGui::Separator();

        float moveSpeed = camera->getMoveSpeed();
        if (ImGui::DragFloat("Move speed", &moveSpeed, 0.1f, 0.0f, 100.0f, "%.1f"))
        {
            camera->setMoveSpeed(moveSpeed);
        }

        float rotationSpeed = camera->getRotationSpeed();
        if (ImGui::DragFloat("Rotation speed", &rotationSpeed, 0.0001f, 0.0f, 0.05f, "%.4f"))
        {
            camera->setRotationSpeed(rotationSpeed);
        }

        ImGui::Separator();

        Color backgroundColor = camera->getBackgroundColor();
        if (ImGui::ColorEdit3("Background", &backgroundColor.x))
        {
            camera->setBackgroundColor(backgroundColor);
        }
    }
}

void ModuleEditor::drawHardwareInfo() const
{
    if (ImGui::CollapsingHeader("Hardware"))
    {
        SYSTEM_INFO systemInfo = {};
        GetSystemInfo(&systemInfo);
        ImGui::Text("CPUs: %u", unsigned(systemInfo.dwNumberOfProcessors));

        MEMORYSTATUSEX memoryStatus = {};
        memoryStatus.dwLength = sizeof(memoryStatus);
        GlobalMemoryStatusEx(&memoryStatus);
        ImGui::Text("System RAM: %.1f GB", float(memoryStatus.ullTotalPhys) / (1024.0f * 1024.0f * 1024.0f));

        struct Feature
        {
            DWORD id;
            const char* name;
        };

        const Feature features[] =
        {
            { PF_RDTSC_INSTRUCTION_AVAILABLE, "RDTSC" },
            { PF_MMX_INSTRUCTIONS_AVAILABLE, "MMX" },
            { PF_XMMI_INSTRUCTIONS_AVAILABLE, "SSE" },
            { PF_XMMI64_INSTRUCTIONS_AVAILABLE, "SSE2" },
            { PF_SSE3_INSTRUCTIONS_AVAILABLE, "SSE3" },
            { PF_SSSE3_INSTRUCTIONS_AVAILABLE, "SSSE3" },
            { PF_SSE4_1_INSTRUCTIONS_AVAILABLE, "SSE41" },
            { PF_SSE4_2_INSTRUCTIONS_AVAILABLE, "SSE42" },
            { PF_AVX_INSTRUCTIONS_AVAILABLE, "AVX" },
            { PF_AVX2_INSTRUCTIONS_AVAILABLE, "AVX2" }
        };

        std::string caps;
        for (const Feature& feature : features)
        {
            if (IsProcessorFeaturePresent(feature.id))
            {
                if (!caps.empty())
                {
                    caps += ", ";
                }
                caps += feature.name;
            }
        }
        ImGui::TextWrapped("Caps: %s", caps.c_str());

        ImGui::Separator();

        DXGI_ADAPTER_DESC1 adapterDesc = {};
        d3d12->getAdapter()->GetDesc1(&adapterDesc);

        char brand[256];
        WideCharToMultiByte(CP_UTF8, 0, adapterDesc.Description, -1, brand, sizeof(brand), nullptr, nullptr);

        ImGui::Text("GPU: vendor %u device %u", adapterDesc.VendorId, adapterDesc.DeviceId);
        ImGui::Text("Brand: %s", brand);

        DXGI_QUERY_VIDEO_MEMORY_INFO memoryInfo = {};
        d3d12->getAdapter()->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memoryInfo);

        const float megabyte = 1024.0f * 1024.0f;
        ImGui::Text("VRAM Budget: %.1f MB", float(memoryInfo.Budget) / megabyte);
        ImGui::Text("VRAM Usage: %.1f MB", float(memoryInfo.CurrentUsage) / megabyte);
        ImGui::Text("VRAM Available: %.1f MB", float(memoryInfo.AvailableForReservation) / megabyte);
        ImGui::Text("VRAM Reserved: %.1f MB", float(memoryInfo.CurrentReservation) / megabyte);
    }
}

void ModuleEditor::drawControls()
{
    if (ImGui::Begin("Controls", &showControls, ImGuiWindowFlags_AlwaysAutoResize))
    {
        struct Control
        {
            const char* input;
            const char* action;
        };

        const Control controls[] =
        {
            { "Right mouse + drag", "Look around" },
            { "Right mouse + W / S", "Move forward / backward" },
            { "Right mouse + A / D", "Move left / right" },
            { "Right mouse + E / Q", "Move up / down" },
            { "Shift (while moving)", "Move twice as fast" },
            { "Middle mouse + drag", "Pan" },
            { "Alt + left mouse + drag", "Orbit around the pivot" },
            { "Alt + right mouse + drag", "Zoom" },
            { "Mouse wheel", "Zoom" },
            { "F", "Focus on the object" },
            { "Left mouse on the gizmo", "Transform the model" }
        };

        if (ImGui::BeginTable("##controls", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit))
        {
            ImGui::TableSetupColumn("Input");
            ImGui::TableSetupColumn("Action");
            ImGui::TableHeadersRow();

            for (const Control& control : controls)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(control.input);
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(control.action);
            }

            ImGui::EndTable();
        }
    }
    ImGui::End();
}

void ModuleEditor::drawAbout()
{
    if (ImGui::Begin("About", &showAbout, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("Engine_VAT");
        ImGui::Text("Engine developed during the AAA Video Game Development Master's classes, 2026-27.");
        ImGui::Text("Author: Victor Andujar Terron");

        ImGui::Separator();

        ImGui::Text("Libraries:");
        ImGui::BulletText("Dear ImGui %s (docking branch)", IMGUI_VERSION);
        ImGui::BulletText("DirectX 12 (feature level 12_0, Shader Model 6.5)");
        ImGui::BulletText("DirectX-Headers (d3dx12.h)");
        ImGui::BulletText("DirectX Tool Kit (SimpleMath, Keyboard, Mouse, GamePad)");
        ImGui::BulletText("DirectXTex %d", DIRECTX_TEX_VERSION);
        ImGui::BulletText("ImGuizmo 1.91.3 WIP");
        ImGui::BulletText("tinygltf 2.8.10");
        ImGui::BulletText("nlohmann/json 3.10.4");
        ImGui::BulletText("debug_draw (Guilherme Lampert)");
        ImGui::BulletText("WinPixEventRuntime 1.0.240308001");

        ImGui::Separator();

        ImGui::Text("License: MIT");
    }
    ImGui::End();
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