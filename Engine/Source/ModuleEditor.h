#pragma once

#include "Module.h"
#include "ImGuiPass.h"

#include <array>

class ModuleD3D12;
class ModuleCamera;
class ModuleShaderDescriptors;

class ModuleEditor : public Module
{
public:
    ModuleEditor(ModuleD3D12* d3d12, ModuleCamera* camera, ModuleShaderDescriptors* shaderDescriptors, HWND hWnd)
        : d3d12(d3d12), camera(camera), shaderDescriptors(shaderDescriptors), hWnd(hWnd) {
    }
    ~ModuleEditor() override = default;

    bool init() override;
    bool cleanUp() override;

    void preRender() override;
    void render() override;
    void postRender() override;

private:
    void drawMainMenu();
    void drawConsole() const;
    void drawConfiguration();
    void drawWindowOptions();
    void applyWindowOptions();
    void drawCameraOptions();
    void drawHardwareInfo() const;
    void drawControls();
    void drawAbout();

private:
    enum { HISTORY_SIZE = 100 };

    ModuleD3D12* d3d12 = nullptr;
    ModuleCamera* camera = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    HWND hWnd = nullptr;

    std::unique_ptr<ImGuiPass> imGuiPass;

    bool showDemo = false;
    bool showControls = false;
    bool showAbout = false;

    std::array<float, HISTORY_SIZE> fpsLog = {};
    std::array<float, HISTORY_SIZE> msLog = {};
    size_t historyIndex = 0;
    size_t historyCount = 0;

    int windowWidth = 0;
    int windowHeight = 0;
    bool fullscreen = false;
    bool resizable = true;
    bool windowChanged = false;
    const char* pendingUrl = nullptr;
    WINDOWPLACEMENT windowPlacement = { sizeof(WINDOWPLACEMENT) };
};