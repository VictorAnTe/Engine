#include "Globals.h"
#include "Mesh.h"
#include "GltfUtils.h"
#include "ModuleResources.h"

#include <crtdbg.h>

bool Mesh::load(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const std::wstring& name, ModuleResources* resources)
{
    materialIndex = primitive.material;

    if (!loadVertices(model, primitive, name, resources))
    {
        return false;
    }

    if (primitive.indices >= 0 && !loadIndices(model, primitive, name, resources))
    {
        return false;
    }

    return true;
}

bool Mesh::loadVertices(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const std::wstring& name, ModuleResources* resources)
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

    // NORMAL is optional: the lighting needs it
    if (!loadAccessorData(vertexData + offsetof(Vertex, normal), sizeof(Vector3), sizeof(Vertex),
        numVertices, model, primitive.attributes, "NORMAL"))
    {
        LOG("Mesh %ls has no valid normals, so it cannot be lit", name.c_str());
    }

    vertexBuffer = resources->createDefaultBuffer(vertices.data(), numVertices * sizeof(Vertex), name + L" Vertex Buffer");
    if (!vertexBuffer)
    {
        return false;
    }

    vertexView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexView.StrideInBytes = sizeof(Vertex);
    vertexView.SizeInBytes = UINT(numVertices * sizeof(Vertex));

    return true;
}

bool Mesh::loadIndices(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const std::wstring& name, ModuleResources* resources)
{
    const tinygltf::Accessor& indAcc = model.accessors[primitive.indices];

    if (indAcc.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT &&
        indAcc.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT &&
        indAcc.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)
    {
        return false;
    }

    indexElementSize = uint32_t(tinygltf::GetComponentSizeInBytes(indAcc.componentType));
    numIndices = uint32_t(indAcc.count);

    std::unique_ptr<uint8_t[]> indices(new uint8_t[numIndices * indexElementSize]);
    if (!loadAccessorData(indices.get(), indexElementSize, indexElementSize, numIndices, model, primitive.indices, indAcc.componentType))
    {
        return false;
    }

    if (indexElementSize == 1) // D3D12 has no 8-bit index format: widen to 16 bits
    {
        std::unique_ptr<uint8_t[]> wide(new uint8_t[numIndices * sizeof(uint16_t)]);
        for (uint32_t i = 0; i < numIndices; ++i)
        {
            reinterpret_cast<uint16_t*>(wide.get())[i] = indices[i];
        }

        indices = std::move(wide);
        indexElementSize = sizeof(uint16_t);
    }

    indexBuffer = resources->createDefaultBuffer(indices.get(), numIndices * indexElementSize, name + L" Index Buffer");
    if (!indexBuffer)
    {
        return false;
    }

    _ASSERTE(indexElementSize == 2 || indexElementSize == 4); // byte indices were widened when loading
    indexView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
    indexView.Format = (indexElementSize == 4) ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
    indexView.SizeInBytes = numIndices * indexElementSize;

    return true;
}