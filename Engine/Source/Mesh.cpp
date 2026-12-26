#include "Globals.h"
#include "Mesh.h"
#include "GltfUtils.h"
#include "ModuleResources.h"

bool Mesh::load(const tinygltf::Model& model, const tinygltf::Primitive& primitive, ModuleResources* resources)
{
    return loadVertices(model, primitive, resources);
}

bool Mesh::loadVertices(const tinygltf::Model& model, const tinygltf::Primitive& primitive, ModuleResources* resources)
{
    auto itPos = primitive.attributes.find("POSITION");
    if (itPos == primitive.attributes.end()) // No position, no geometry data
    {
        return false;
    }

    numVertices = uint32_t(model.accessors[itPos->second].count);

    std::vector<Vertex> vertices(numVertices); // Freed automatically
    uint8_t* vertexData = reinterpret_cast<uint8_t*>(vertices.data()); // Vertex buffer as a byte (uint8_t*) buffer

    if (!loadAccessorData(vertexData + offsetof(Vertex, position), sizeof(Vector3), sizeof(Vertex),
        numVertices, model, itPos->second))
    {
        return false;
    }

    // TEXCOORD_0 is optional: SimpleMath vectors default to zero
    loadAccessorData(vertexData + offsetof(Vertex, texCoord0), sizeof(Vector2), sizeof(Vertex),
        numVertices, model, primitive.attributes, "TEXCOORD_0");

    vertexBuffer = resources->createDefaultBuffer(vertices.data(), numVertices * sizeof(Vertex));
    if (!vertexBuffer)
    {
        return false;
    }

    vertexView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexView.StrideInBytes = sizeof(Vertex);
    vertexView.SizeInBytes = UINT(numVertices * sizeof(Vertex));

    return true;
}
