#pragma once

#include "RenderDocDebugBase.hpp"
#include "utils.hpp"
#include <directx/d3dx12.h>
#include <dxgi1_4.h>
#include <wil/resource.h>
#include <winrt/base.h>

#ifdef USE_RENDERDOC
class Renderer : public RENDERDOC_DEBUG_BASE_API_CLASS
#else
class Renderer
#endif
{
  private:
    static constexpr UINT swapChainBuffersN = 2;

    winrt::com_ptr<ID3D12Device> m_d3d12device;
    winrt::com_ptr<ID3D12CommandAllocator> m_commandAllocator;
    winrt::com_ptr<ID3D12CommandQueue> m_commandQueue;
    winrt::com_ptr<ID3D12GraphicsCommandList> m_graphicsCommandList;
    winrt::com_ptr<IDXGISwapChain3> m_swapChain;
    winrt::com_ptr<ID3D12Fence> m_fence;
    winrt::com_ptr<ID3D12DescriptorHeap> m_descriptorHeap;
    winrt::com_ptr<ID3D12PipelineState> m_initialPipelineState;
    CD3DX12_CPU_DESCRIPTOR_HANDLE m_rtvDescHandle{};
    CD3DX12_CPU_DESCRIPTOR_HANDLE m_currentRenderTargetView{};
    D3D12_RESOURCE_BARRIER m_barrierToPresent =
        CD3DX12_RESOURCE_BARRIER::Transition(nullptr, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    D3D12_RESOURCE_BARRIER m_barrierToRender =
        CD3DX12_RESOURCE_BARRIER::Transition(nullptr, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    UINT m_rtvDescriptorSize{};
    HWND m_windowHandle;
    SIZE_T m_frameIdx = 0;
    UINT m_width{};
    UINT m_height{};
    wil::unique_event m_synchEvent;
    Color m_bgColor{0.F, 0.F, 0.F, 1.F};

    void incrementFrameIdx() noexcept;
    void bindSwapChainBufsTosDescriptors();
    void frameBegin();
    void frameEnd();
    virtual void setupCommands() = 0;
    void waitForGPU();
    DebugOnly(bool safeToDestruct = false);

  protected:
    [[nodiscard]] const winrt::com_ptr<ID3D12Device> &get_d3d12device() const noexcept;
    [[nodiscard]] const winrt::com_ptr<ID3D12CommandAllocator> &get_commandAllocator() const noexcept;
    [[nodiscard]] const winrt::com_ptr<ID3D12CommandQueue> &get_commandQueue() const noexcept;
    [[nodiscard]] const winrt::com_ptr<ID3D12GraphicsCommandList> &get_graphicsCommandList() const noexcept;
    [[nodiscard]] const winrt::com_ptr<IDXGISwapChain3> &get_swapChain() const noexcept;
    [[nodiscard]] const winrt::com_ptr<ID3D12Fence> &get_fence() const noexcept;
    [[nodiscard]] const winrt::com_ptr<ID3D12DescriptorHeap> &get_descriptorHeap() const noexcept;
    [[nodiscard]] const CD3DX12_CPU_DESCRIPTOR_HANDLE &get_currentRenderTargetView() const noexcept;
    [[nodiscard]] HWND get_HWND() const noexcept;
    [[nodiscard]] UINT get_width() const noexcept;
    [[nodiscard]] UINT get_height() const noexcept;
    void set_initialPipelineState(winrt::com_ptr<ID3D12PipelineState> &&initialPipelineState) noexcept;

  public:
    virtual ~Renderer();
    Renderer(HWND handle);
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    [[nodiscard]] SIZE_T get_frameIdx() const noexcept;
    void changeResolution(UINT width, UINT height);
    void render();
    void shutdown();
    void set_bgColor(const Color &color) noexcept;
    virtual void update()
    {
    }
};
