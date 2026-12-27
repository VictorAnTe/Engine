#include "Globals.h"
#include "ModuleExercise2.h"
#include "ModuleResources.h"

bool ModuleExercise2::init()
{
    const float vertices[] =
    {
        -0.5f, -0.5f, 0.0f,
        -0.5f,  0.5f, 0.0f,
         0.5f,  0.5f, 0.0f,
         0.5f, -0.5f, 0.0f
    };

    const uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };

    vertexBuffer = resources->createDefaultBuffer(vertices, sizeof(vertices), L"Exercise2 Vertex Buffer");
    if (!vertexBuffer)
    {
        return false;
    }

    indexBuffer = resources->createDefaultBuffer(indices, sizeof(indices), L"Exercise2 Index Buffer");
    if (!indexBuffer)
    {
        return false;
    }

    return true;
}

bool ModuleExercise2::cleanUp()
{
    indexBuffer.Reset();
    vertexBuffer.Reset();

    return true;
}