#include "Globals.h"
#include "ModuleExercise3.h"
#include "ModuleResources.h"
#include "ModuleD3D12.h"

struct Vertex
{
    float x, y, z;
};

bool ModuleExercise3::init()
{
    if (!createVertexBuffer())
    {
        return false;
    }

    if (!createRootSignature())
    {
        return false;
    }

    return true;
}

bool ModuleExercise3::createVertexBuffer()
{
    Vertex vertices[3] =
    {
        { -1.0f, -1.0f, 0.0f },
        { 0.0f,  1.0f, 0.0f },
        { 1.0f, -1.0f, 0.0f }
    };

    vertexBuffer = resources->createDefaultBuffer(vertices, sizeof(vertices));
    if (!vertexBuffer)
    {
        return false;
    }

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = sizeof(vertices);
    vertexBufferView.StrideInBytes = sizeof(Vertex);

    return true;
}

bool ModuleExercise3::createRootSignature()
{
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.Init(0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
    {
        return false;
    }

    if (FAILED(d3d12->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
    {
        return false;
    }

    return true;
}