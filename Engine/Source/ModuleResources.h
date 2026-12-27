#pragma once

#include "Module.h"

#include <filesystem>

class ModuleD3D12;

namespace DirectX { class ScratchImage; }

class ModuleResources : public Module
{
    // Public methods
public:
    ModuleResources(ModuleD3D12* d3d12) : d3d12(d3d12) {}
    ~ModuleResources() override = default;

    bool init() override;
    bool cleanUp() override;

    ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size, const std::wstring& name);
    ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size, const std::wstring& name);
    ComPtr<ID3D12Resource> createTextureFromFile(const std::filesystem::path& filePath);

    // Private methods
private:
    bool loadImage(const std::filesystem::path& filePath, DirectX::ScratchImage& image);

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;

    ComPtr<ID3D12CommandAllocator> commandAllocator;
    ComPtr<ID3D12GraphicsCommandList> commandList;
};