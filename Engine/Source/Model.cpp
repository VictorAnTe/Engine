#include "Globals.h"
#include "Model.h"
#include "GltfUtils.h"

bool Model::load(const char* assetFileName)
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

    if (loadOk)
    {
        LOG("Loaded %s: %zu meshes, %zu materials", assetFileName, model.meshes.size(), model.materials.size());
    }
    else
    {
        LOG("Error loading %s: %s", assetFileName, error.c_str());
    }

    return loadOk;
}
