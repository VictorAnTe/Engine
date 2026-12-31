#pragma once

class ModuleResources;

namespace tinygltf
{
    class Model;
    struct Primitive;
}

class Mesh
{
    // Public types
public:
    struct Vertex
    {
        Vector3 position;
        Vector2 texCoord0;
        Vector3 normal;
    };

    // Public methods
public:
    bool load(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const std::wstring& name, ModuleResources* resources);

    uint32_t getNumVertices() const { return numVertices; }
    uint32_t getNumIndices() const { return numIndices; }
    int getMaterialIndex() const { return materialIndex; }
    bool hasIndices() const { return numIndices > 0; }
    const D3D12_VERTEX_BUFFER_VIEW& getVertexBufferView() const { return vertexView; }
    const D3D12_INDEX_BUFFER_VIEW& getIndexBufferView() const { return indexView; }

    // Private methods
private:
    bool loadVertices(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const std::wstring& name, ModuleResources* resources);
    bool loadIndices(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const std::wstring& name, ModuleResources* resources);

    // Private variables
private:
    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexView = {};
    uint32_t numVertices = 0;

    ComPtr<ID3D12Resource> indexBuffer;
    D3D12_INDEX_BUFFER_VIEW indexView = {};
    uint32_t numIndices = 0;
    uint32_t indexElementSize = 0;

    int materialIndex = -1;
};