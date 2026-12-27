#include "Globals.h"
#include "ModuleResources.h"
#include "ModuleD3D12.h"

#include "DirectXTex.h"

bool ModuleResources::init()
{
    ID3D12Device5* device = d3d12->getDevice();

    if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator))))
    {
        return false;
    }

    if (FAILED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList))))
    {
        return false;
    }

    return true;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size, const std::wstring& name)
{
    ComPtr<ID3D12Resource> buffer;

    D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
    CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);

    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer))))
    {
        return nullptr;
    }

    buffer->SetName(name.c_str());

    BYTE* mappedData = nullptr;
    CD3DX12_RANGE readRange(0, 0);

    if (FAILED(buffer->Map(0, &readRange, reinterpret_cast<void**>(&mappedData))))
    {
        return nullptr;
    }

    memcpy(mappedData, data, size);
    buffer->Unmap(0, nullptr);

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size, const std::wstring& name)
{
    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES defaultHeap(D3D12_HEAP_TYPE_DEFAULT);
    D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer))))
    {
        return nullptr;
    }

    buffer->SetName(name.c_str());

    ComPtr<ID3D12Resource> stagingBuffer = createUploadBuffer(data, size, name + L" Staging");
    if (!stagingBuffer)
    {
        return nullptr;
    }

    if (FAILED(commandAllocator->Reset()))
    {
        return nullptr;
    }

    if (FAILED(commandList->Reset(commandAllocator.Get(), nullptr)))
    {
        return nullptr;
    }

    commandList->CopyResource(buffer.Get(), stagingBuffer.Get());

    if (FAILED(commandList->Close()))
    {
        return nullptr;
    }

    ID3D12CommandList* commandLists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(_countof(commandLists), commandLists);

    d3d12->waitForGPU();

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createTextureFromFile(const std::filesystem::path& filePath)
{
    DirectX::ScratchImage image;
    if (!loadImage(filePath, image))
    {
        return nullptr;
    }

    const DirectX::TexMetadata& metaData = image.GetMetadata();
    ID3D12Device5* device = d3d12->getDevice();

    ComPtr<ID3D12Resource> texture;

    D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(metaData.format, UINT64(metaData.width), UINT(metaData.height), UINT16(metaData.arraySize), UINT16(metaData.mipLevels));
    CD3DX12_HEAP_PROPERTIES defaultHeap(D3D12_HEAP_TYPE_DEFAULT);

    if (FAILED(device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&texture))))
    {
        return nullptr;
    }

    texture->SetName(filePath.c_str());

    ComPtr<ID3D12Resource> stagingBuffer;

    UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));
    CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
    D3D12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);

    if (FAILED(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stagingBuffer))))
    {
        return nullptr;
    }

    std::vector<D3D12_SUBRESOURCE_DATA> subData;
    subData.reserve(image.GetImageCount());

    for (size_t item = 0; item < metaData.arraySize; ++item)
    {
        for (size_t level = 0; level < metaData.mipLevels; ++level)
        {
            const DirectX::Image* subImage = image.GetImage(level, item, 0);
            D3D12_SUBRESOURCE_DATA data = { subImage->pixels, LONG_PTR(subImage->rowPitch), LONG_PTR(subImage->slicePitch) };
            subData.push_back(data);
        }
    }

    if (FAILED(commandAllocator->Reset()))
    {
        return nullptr;
    }

    if (FAILED(commandList->Reset(commandAllocator.Get(), nullptr)))
    {
        return nullptr;
    }

    if (UpdateSubresources(commandList.Get(), texture.Get(), stagingBuffer.Get(), 0, 0, UINT(subData.size()), subData.data()) == 0)
    {
        commandList->Close();
        return nullptr;
    }

    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    commandList->ResourceBarrier(1, &barrier);

    if (FAILED(commandList->Close()))
    {
        return nullptr;
    }

    ID3D12CommandList* commandLists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(_countof(commandLists), commandLists);

    d3d12->waitForGPU();

    return texture;
}

bool ModuleResources::loadImage(const std::filesystem::path& filePath, DirectX::ScratchImage& image)
{
    std::wstring extension = filePath.extension().wstring();
    HRESULT hr;

    if (_wcsicmp(extension.c_str(), L".dds") == 0)
    {
        hr = DirectX::LoadFromDDSFile(filePath.c_str(), DirectX::DDS_FLAGS_NONE, nullptr, image);
    }
    else if (_wcsicmp(extension.c_str(), L".tga") == 0)
    {
        hr = DirectX::LoadFromTGAFile(filePath.c_str(), nullptr, image);
    }
    else
    {
        hr = DirectX::LoadFromWICFile(filePath.c_str(), DirectX::WIC_FLAGS_NONE, nullptr, image);
    }

    if (FAILED(hr))
    {
        return false;
    }

    if (image.GetMetadata().mipLevels == 1 && !DirectX::IsCompressed(image.GetMetadata().format))
    {
        DirectX::ScratchImage mipChain;
        if (FAILED(DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_DEFAULT, 0, mipChain)))
        {
            return false;
        }

        image = std::move(mipChain);
    }

    return true;
}

bool ModuleResources::cleanUp()
{
    commandList.Reset();
    commandAllocator.Reset();

    return true;
}