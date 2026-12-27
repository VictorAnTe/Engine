#include "Globals.h"
#include "Model.h"
#include "GltfUtils.h"

namespace
{
    // glTF names are std::string, but D3D12 debug names use wide characters. Only valid for ASCII names
    std::wstring toWideString(const std::string& text)
    {
        return std::wstring(text.begin(), text.end());
    }
}

bool Model::load(const char* assetFileName, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors)
{
    tinygltf::TinyGLTF gltfContext;
    tinygltf::Model model;
    std::string error, warning;

    // For .glb files, use LoadBinaryFromFile with the same arguments
    const bool loadOk = gltfContext.LoadASCIIFromFile(&model, &error, &warning, assetFileName);

    if (!warning.empty())
    {
        LOG("Warning loading %s: %s", assetFileName, warning.c_str());
    }

    if (!loadOk)
    {
        LOG("Error loading %s: %s", assetFileName, error.c_str());
        return false;
    }

    if (!loadMeshes(model, resources))
    {
        LOG("Error loading the meshes of %s", assetFileName);
        return false;
    }

    // Texture URIs are relative to the folder of the glTF file
    std::string basePath(assetFileName);
    basePath.resize(basePath.find_last_of("/\\") + 1);

    if (!loadMaterials(model, basePath.c_str(), resources, shaderDescriptors))
    {
        LOG("Error loading the materials of %s", assetFileName);
        return false;
    }

    LOG("Loaded %s: %zu meshes, %zu materials", assetFileName, meshes.size(), materials.size());

    return true;
}

const BasicMaterial& Model::getMaterial(const Mesh& mesh) const
{
    const int index = mesh.getMaterialIndex();

    return index >= 0 ? materials[index] : materials.back();
}

bool Model::loadMeshes(const tinygltf::Model& model, ModuleResources* resources)
{
    for (const tinygltf::Mesh& gltfMesh : model.meshes)
    {
        for (const tinygltf::Primitive& primitive : gltfMesh.primitives)
        {
            if (primitive.mode != TINYGLTF_MODE_TRIANGLES)
            {
                LOG("Skipped a primitive of mesh %s: only triangles are supported", gltfMesh.name.c_str());
                continue;
            }

            Mesh mesh;
            if (!mesh.load(model, primitive, toWideString(gltfMesh.name), resources))
            {
                return false;
            }

            LOG("Mesh %s: %u vertices, %u indices", gltfMesh.name.c_str(), mesh.getNumVertices(), mesh.getNumIndices());

            needsDefaultMaterial = needsDefaultMaterial || mesh.getMaterialIndex() < 0;
            meshes.push_back(std::move(mesh));
        }
    }

    return true;
}

bool Model::loadMaterials(const tinygltf::Model& model, const char* basePath, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors)
{
    materials.reserve(model.materials.size() + 1);

    for (const tinygltf::Material& gltfMaterial : model.materials)
    {
        BasicMaterial material;
        if (!material.load(model, gltfMaterial.pbrMetallicRoughness, basePath, toWideString(gltfMaterial.name), resources, shaderDescriptors))
        {
            return false;
        }

        materials.push_back(std::move(material));
    }

    // Primitives without a material use the glTF default one, stored in the last position
    if (needsDefaultMaterial)
    {
        BasicMaterial material;
        if (!material.load(model, tinygltf::PbrMetallicRoughness(), basePath, L"Default Material", resources, shaderDescriptors))
        {
            return false;
        }

        materials.push_back(std::move(material));
    }

    return true;
}