#include "Globals.h"
#include "Application.h"
#include "ModuleInput.h"
#include "ModuleD3D12.h"
#include "ModuleResources.h"
#include "ModuleRingBuffer.h"
#include "ModuleEditor.h"
#include "ModuleCamera.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleSampler.h"

#include "ModuleExercise1.h"
#include "ModuleExercise2.h"
#include "ModuleExercise3.h"
#include "ModuleExercise4.h"
#include "ModuleExercise5.h"
#include "ModuleExercise6.h"
#include "ModuleExercise7.h"


Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    modules.push_back(new ModuleInput((HWND)hWnd));

    ModuleD3D12* d3d12 = new ModuleD3D12((HWND)hWnd);
    modules.push_back(d3d12);

    ModuleResources* resources = new ModuleResources(d3d12);
    modules.push_back(resources);

    ModuleRingBuffer* ringBuffer = new ModuleRingBuffer(d3d12);
    modules.push_back(ringBuffer);

    ModuleCamera* camera = new ModuleCamera(d3d12);
    modules.push_back(camera);

    ModuleSampler* sampler = new ModuleSampler(d3d12);
    modules.push_back(sampler);

    ModuleShaderDescriptors* shaderDescriptors = new ModuleShaderDescriptors(d3d12, sampler);
    modules.push_back(shaderDescriptors);

    bool editor = false;

    if (argc <= 1)
    {
        modules.push_back(new ModuleExercise7(d3d12, resources, ringBuffer, camera, shaderDescriptors, sampler));
        editor = true;
    }

    for (int i = 0; i < argc; ++i)
    {
        if (wcscmp(argv[i], L"Exercise1") == 0)
        {
            modules.push_back(new ModuleExercise1(d3d12));
        }
        if (wcscmp(argv[i], L"Exercise2") == 0)
        {
            modules.push_back(new ModuleExercise2(resources));
        }
        if (wcscmp(argv[i], L"Exercise3") == 0)
        {
            modules.push_back(new ModuleExercise3(d3d12, resources));
        }
        if (wcscmp(argv[i], L"Exercise4") == 0)
        {
            modules.push_back(new ModuleExercise4(d3d12, resources));
        }
        if (wcscmp(argv[i], L"Exercise5") == 0)
        {
            modules.push_back(new ModuleExercise5(d3d12, resources, camera, shaderDescriptors, sampler));
        }
        if (wcscmp(argv[i], L"Exercise6") == 0)
        {
            modules.push_back(new ModuleExercise6(d3d12, resources, camera, shaderDescriptors, sampler));
        }
        if (wcscmp(argv[i], L"Exercise7") == 0)
        {
            modules.push_back(new ModuleExercise7(d3d12, resources, ringBuffer, camera, shaderDescriptors, sampler));
        }
        if (wcscmp(argv[i], L"Editor") == 0)
        {
            editor = true;
        }
    }

    if (editor)
    {
        modules.push_back(new ModuleEditor(d3d12, camera, shaderDescriptors, (HWND)hWnd));
    }
}

Application::~Application()
{
    cleanUp();

    for(auto it = modules.rbegin(); it != modules.rend(); ++it)
    {
        delete *it;
    }
}

bool Application::init()
{
    bool ret = true;

    for(auto it = modules.begin(); it != modules.end() && ret; ++it)
        ret = (*it)->init();

    lastMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    return ret;
}

void Application::update()
{
    using namespace std::chrono_literals;

    // Update milis
    uint64_t currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedMilis = currentMilis - lastMilis;
    lastMilis = currentMilis;
    tickSum -= tickList[tickIndex];
    tickSum += elapsedMilis;
    tickList[tickIndex] = elapsedMilis;
    tickIndex = (tickIndex + 1) % MAX_FPS_TICKS;

    if (!app->paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->preRender();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->render();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->postRender();
    }
}

void Application::resize(unsigned width, unsigned height)
{
    for (auto it = modules.begin(); it != modules.end(); ++it)
        (*it)->resize(width, height);
}

bool Application::cleanUp()
{
    bool ret = true;

    for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
        ret = (*it)->cleanUp();

    return ret;
}
