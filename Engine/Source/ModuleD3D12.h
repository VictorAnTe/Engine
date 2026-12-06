#pragma once

#include "Module.h"

class ModuleD3D12 : public Module
{
// Public methods
public:
    ModuleD3D12(HWND hWnd) : hWnd(hWnd) {}
    ~ModuleD3D12() override = default;

    bool init() override;
    bool cleanUp() override;

    void preRender() override;
    void postRender() override;

    void resize(unsigned width, unsigned height) override;
    void waitForGPU();

    // Public getters
    ID3D12Device5* getDevice() const { return device.Get(); }
    IDXGIAdapter4* getAdapter() const { return adapter.Get(); }
    ID3D12GraphicsCommandList* getCommandList() const { return commandList.Get(); }
    ID3D12CommandAllocator* getCommandAllocator() const { return commandAllocators[currentIndex].Get(); }
    ID3D12CommandQueue* getCommandQueue() const { return commandQueue.Get(); }
    IDXGISwapChain3* getSwapChain() const { return swapChain.Get(); }

    ID3D12Resource* getCurrentBackBuffer() const;
    D3D12_CPU_DESCRIPTOR_HANDLE getCurrentRTVHandle() const;
    D3D12_CPU_DESCRIPTOR_HANDLE getDSVHandle() const;
    void getWindowSize(unsigned& width, unsigned& height) const;

// Private methods
private:
    bool createFactory();
    bool createAdapter();
    bool createDevice();
    void setupInfoQueue();

    bool createCommandQueue();
    bool createCommandAllocator();
    bool createCommandList();
    bool createSwapChain();
    bool createRTVDescriptorHeap();
    bool createRenderTargetViews();
    bool createDSVDescriptorHeap();
    bool createDepthBuffer();
    bool createFence();
    void waitForFence(UINT64 value);

// Private variables
private:
    HWND hWnd = nullptr;

    ComPtr<IDXGIFactory6> factory;
    ComPtr<IDXGIAdapter4> adapter;
    ComPtr<ID3D12Device5> device;

    ComPtr<ID3D12CommandQueue> commandQueue;
    ComPtr<ID3D12CommandAllocator> commandAllocators[FRAMES_IN_FLIGHT];
    ComPtr<ID3D12GraphicsCommandList> commandList;
    ComPtr<IDXGISwapChain3> swapChain;
    ComPtr<ID3D12DescriptorHeap> rtvDescriptorHeap;
    UINT rtvDescriptorSize = 0;
    ComPtr<ID3D12Resource> backBuffers[FRAMES_IN_FLIGHT];
    ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap;
    ComPtr<ID3D12Resource> depthBuffer;

    ComPtr<ID3D12Fence> fence;
    HANDLE event = nullptr;
    UINT64 fenceValue = 0;
    UINT64 fenceValues[FRAMES_IN_FLIGHT] = {};
    unsigned currentIndex = 0;
};