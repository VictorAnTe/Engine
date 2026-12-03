#include "Globals.h"
#include "ModuleEditor.h"
#include "ModuleD3D12.h"

bool ModuleEditor::init()
{
    imGuiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), hWnd);

    return true;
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