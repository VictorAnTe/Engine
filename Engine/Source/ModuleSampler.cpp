#include "Globals.h"
#include "ModuleSampler.h"
#include "ModuleD3D12.h"

bool ModuleSampler::init()
{
    ID3D12Device5* device = d3d12->getDevice();

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    heapDesc.NumDescriptors = COUNT;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap))))
    {
        return false;
    }

    samplerHeap->SetName(L"Sampler Descriptor Heap");
    samplerDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

    createDefaultSamplers();

    return true;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleSampler::getCPUHandle(Type type) const
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(samplerHeap->GetCPUDescriptorHandleForHeapStart(), type, samplerDescriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleSampler::getGPUHandle(Type type) const
{
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplerHeap->GetGPUDescriptorHandleForHeapStart(), type, samplerDescriptorSize);
}

void ModuleSampler::createDefaultSamplers()
{
    const D3D12_SAMPLER_DESC samplers[COUNT] =
    {
        // LINEAR_WRAP
        {
            D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NONE,{ 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, D3D12_FLOAT32_MAX
        },
        // LINEAR_CLAMP
        {
            D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NONE,{ 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, D3D12_FLOAT32_MAX
        },
        // POINT_WRAP
        {
            D3D12_FILTER_MIN_MAG_MIP_POINT,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NONE,{ 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, D3D12_FLOAT32_MAX
        },
        // POINT_CLAMP
        {
            D3D12_FILTER_MIN_MAG_MIP_POINT,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NONE,{ 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, D3D12_FLOAT32_MAX
        }
    };

    ID3D12Device5* device = d3d12->getDevice();

    for (int i = 0; i < COUNT; ++i)
    {
        device->CreateSampler(&samplers[i], getCPUHandle(Type(i)));
    }
}

bool ModuleSampler::cleanUp()
{
    samplerHeap.Reset();

    return true;
}