#pragma once

#include "BasicMaterial.h"
#include "Mesh.h"

#include <vector>

class Model
{
    // Public methods
public:
    bool load(const char* assetFileName, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors);

    void setModelMatrix(const Matrix& matrix) { modelMatrix = matrix; }

    const Matrix& getModelMatrix() const { return modelMatrix; }
    const std::vector<Mesh>& getMeshes() const { return meshes; }
    std::vector<BasicMaterial>& getMaterials() { return materials; }
    const BasicMaterial& getMaterial(const Mesh& mesh) const;

    // Private methods
private:
    bool loadMeshes(const tinygltf::Model& model, ModuleResources* resources);
    bool loadMaterials(const tinygltf::Model& model, const char* basePath, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors);

    // Private variables
private:
    std::vector<Mesh> meshes;
    std::vector<BasicMaterial> materials;
    Matrix modelMatrix = Matrix::Identity;
    bool needsDefaultMaterial = false;
};
