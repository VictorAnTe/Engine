#pragma once

class ModuleResources;
class ModuleShaderDescriptors;

namespace tinygltf
{
    class Model;
    struct PbrMetallicRoughness;
}

struct PhongMaterialData
{
    XMFLOAT4 diffuseColour;
    float Kd;
    float Ks;
    float shininess;
    BOOL hasDiffuseTex;
};

class BasicMaterial
{
    // Public methods
public:
    bool load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const char* basePath,
        const std::wstring& name, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors);

    D3D12_GPU_VIRTUAL_ADDRESS getMaterialBufferAddress() const { return materialBuffer->GetGPUVirtualAddress(); }
    UINT getColourTexSRV() const { return colourTexSRV; }
    bool hasColourTex() const { return colourTex != nullptr; }
    const std::wstring& getName() const { return name; }

    const PhongMaterialData& getPhongMaterial() const { return phongMaterial; }
    void setPhongMaterial(const PhongMaterialData& data) { phongMaterial = data; }

    // Private methods
private:
    bool loadColourTexture(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const char* basePath, ModuleResources* resources);
    bool createMaterialBuffer(const std::wstring& name, ModuleResources* resources);

    // Private variables
private:
    std::wstring name;
    Vector4 colour = Vector4::One;
    ComPtr<ID3D12Resource> colourTex;
    UINT colourTexSRV = 0;
    ComPtr<ID3D12Resource> materialBuffer;
    PhongMaterialData phongMaterial = {};
};