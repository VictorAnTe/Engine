#pragma once

#include "Module.h"
#include "ImGuiPass.h"

class ModuleD3D12;

class ModuleEditor : public Module
{
public:
    ModuleEditor(ModuleD3D12* d3d12, HWND hWnd) : d3d12(d3d12), hWnd(hWnd) {}
    ~ModuleEditor() override = default;

    bool init() override;
    bool cleanUp() override;

    void preRender() override;
    void render() override;

private:
    void drawMainMenu();
    void drawConsole();
    void drawConfiguration();

private:
    enum { HISTORY_SIZE = 100 };

    ModuleD3D12* d3d12 = nullptr;
    HWND hWnd = nullptr;

    std::unique_ptr<ImGuiPass> imGuiPass;

    bool showDemo = false;

    std::vector<float> fpsLog;
    std::vector<float> msLog;
};