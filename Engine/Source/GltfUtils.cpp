#include "Globals.h"

#define TINYGLTF_IMPLEMENTATION
#include "GltfUtils.h"

bool loadAccessorData(uint8_t* data, size_t elemSize, size_t stride, size_t elemCount, const tinygltf::Model& model,
    int accessorIndex, int componentType)
{
    const tinygltf::Accessor& accessor = model.accessors[accessorIndex];

    if (accessor.bufferView < 0 || accessor.sparse.isSparse)
    {
        return false;
    }

    if (accessor.componentType != componentType)
    {
        return false;
    }

    const size_t accessorElemSize = size_t(tinygltf::GetComponentSizeInBytes(accessor.componentType)) * size_t(tinygltf::GetNumComponentsInType(accessor.type));
    if (elemCount != accessor.count || elemSize != accessorElemSize)
    {
        return false;
    }

    const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
    const tinygltf::Buffer& buffer = model.buffers[bufferView.buffer];

    const int byteStride = accessor.ByteStride(bufferView);
    if (byteStride <= 0)
    {
        return false;
    }

    const uint8_t* source = buffer.data.data() + bufferView.byteOffset + accessor.byteOffset;
    for (size_t i = 0; i < elemCount; ++i)
    {
        memcpy(data + i * stride, source + i * byteStride, elemSize);
    }

    return true;
}

bool loadAccessorData(uint8_t* data, size_t elemSize, size_t stride, size_t elemCount, const tinygltf::Model& model,
    const std::map<std::string, int>& attributes, const char* accessorName)
{
    auto it = attributes.find(accessorName);
    if (it != attributes.end())
    {
        return loadAccessorData(data, elemSize, stride, elemCount, model, it->second);
    }

    return false;
}