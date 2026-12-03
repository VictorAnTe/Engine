#include "Globals.h"
#include "ModuleExercise3.h"
#include "ModuleResources.h"

struct Vertex
{
    float x, y, z;
};

bool ModuleExercise3::init()
{
    if (!createVertexBuffer())
    {
        return false;
    }

    return true;
}

bool ModuleExercise3::createVertexBuffer()
{
    Vertex vertices[3] =
    {
        { -1.0f, -1.0f, 0.0f },
        { 0.0f,  1.0f, 0.0f },
        { 1.0f, -1.0f, 0.0f }
    };

    vertexBuffer = resources->createDefaultBuffer(vertices, sizeof(vertices));

    return vertexBuffer != nullptr;
}