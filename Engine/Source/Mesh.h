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
    };

    // Public methods
public:
    bool load(const tinygltf::Model& model, const tinygltf::Primitive& primitive, ModuleResources* resources);

    uint32_t getNumVertices() const { return numVertices; }
    const D3D12_VERTEX_BUFFER_VIEW& getVertexBufferView() const { return vertexView; }

    // Private methods
private:
    bool loadVertices(const tinygltf::Model& model, const tinygltf::Primitive& primitive, ModuleResources* resources);

    // Private variables
private:
    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexView = {};
    uint32_t numVertices = 0;
};
