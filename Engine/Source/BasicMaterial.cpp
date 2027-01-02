#include "Globals.h"
#include "BasicMaterial.h"
#include "GltfUtils.h"
#include "ModuleResources.h"
#include "ModuleShaderDescriptors.h"

namespace
{
    // glTF has no Phong attributes, so every material starts with these values
    const float DEFAULT_KD = 0.85f;
    const float DEFAULT_KS = 0.35f;
    const float DEFAULT_SHININESS = 32.0f;

    // Aligned to 256 bytes because createDefaultBuffer reads the whole constant buffer size from this structure
    struct alignas(D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT) MaterialData
    {
        Vector4 baseColour;
        BOOL hasColourTexture; // use BOOL (4 bytes) instead of C++ bool (1 byte), as HLSL bool is 4 bytes long
    };
}

bool BasicMaterial::load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const char* basePath,
    const std::wstring& name, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors)
{
    this->name = name;
    colour = Vector4(float(material.baseColorFactor[0]), float(material.baseColorFactor[1]),
        float(material.baseColorFactor[2]), float(material.baseColorFactor[3]));

    if (!loadColourTexture(model, material, basePath, resources))
    {
        return false;
    }

    // Without a texture, bind a null descriptor instead
    colourTexSRV = colourTex ? shaderDescriptors->createSRV(colourTex.Get()) : shaderDescriptors->createNullTexture2DSRV();

    phongMaterial.diffuseColour = colour;
    phongMaterial.Kd = DEFAULT_KD;
    phongMaterial.Ks = DEFAULT_KS;
    phongMaterial.shininess = DEFAULT_SHININESS;
    phongMaterial.hasDiffuseTex = colourTex ? TRUE : FALSE;

    return createMaterialBuffer(name, resources);
}

bool BasicMaterial::loadColourTexture(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const char* basePath, ModuleResources* resources)
{
    if (material.baseColorTexture.index >= 0)
    {
        const tinygltf::Texture& texture = model.textures[material.baseColorTexture.index];
        if (texture.source >= 0)
        {
            const tinygltf::Image& image = model.images[texture.source];
            if (!image.uri.empty())
            {
                const std::string texturePath = std::string(basePath) + image.uri;

                colourTex = resources->createTextureFromFile(texturePath);
                if (!colourTex)
                {
                    LOG("Error loading texture %s", texturePath.c_str());
                    return false;
                }
            }
        }
    }

    return true;
}

bool BasicMaterial::createMaterialBuffer(const std::wstring& name, ModuleResources* resources)
{
    MaterialData materialData = {};
    materialData.baseColour = colour;
    materialData.hasColourTexture = colourTex ? TRUE : FALSE;

    materialBuffer = resources->createDefaultBuffer(&materialData, alignUp(sizeof(MaterialData), D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT),
        name + L" Constant Buffer");

    return materialBuffer != nullptr;
}
