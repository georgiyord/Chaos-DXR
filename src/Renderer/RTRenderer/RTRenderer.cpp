#include "Renderers/RTRenderer/RTRenderer.hpp"
#include "Renderers/BaseRenderer.hpp"
#include <combaseapi.h>
#include <directx/d3d12.h>
#include <directx/d3dx12_core.h>
#include <directx/d3dx12_root_signature.h>
#include <directx/dxgiformat.h>
#include <wil/result_macros.h>
#include <wrl/client.h>

void RTRenderer::setupCommands(const FrameData &frameData)
{
    (void)frameData;
}
ComPtr<ID3D12PipelineState1> RTRenderer::setupPipelineState()
{
    ComPtr<ID3D12PipelineState1> pipelineState;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC PSOdesc;

    get_d3d12device()->CreateGraphicsPipelineState(&PSOdesc, IID_PPV_ARGS(pipelineState.GetAddressOf()));
    return pipelineState;
}

void RTRenderer::init()
{
    THROW_IF_FAILED(get_graphicsCommandList().As(&m_RTGraphicsCommandList));

    ComPtr<ID3D12Resource> mainTexture;
    CD3DX12_HEAP_PROPERTIES heapProp{D3D12_HEAP_TYPE_DEFAULT};
    auto resourceDesc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_R8G8B8A8_UNORM, get_width(), get_height());
    resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    get_d3d12device()->CreateCommittedResource(&heapProp, D3D12_HEAP_FLAG_NONE, &resourceDesc,
                                               D3D12_RESOURCE_STATE_COMMON, nullptr,
                                               IID_PPV_ARGS(mainTexture.GetAddressOf()));

    D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc = {
        .Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
        .NumDescriptors = 1,
        .Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE,
        .NodeMask = 0,
    };
    ComPtr<ID3D12DescriptorHeap> descriptorHeap;
    get_d3d12device()->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(descriptorHeap.GetAddressOf()));

    auto uavDesc = CD3DX12_UNORDERED_ACCESS_VIEW_DESC::Tex2D(DXGI_FORMAT_R8G8B8A8_UNORM);
    get_d3d12device()->CreateUnorderedAccessView(mainTexture.Get(), nullptr, &uavDesc,
                                                 descriptorHeap->GetCPUDescriptorHandleForHeapStart());

    CD3DX12_DESCRIPTOR_RANGE descritptorRange{D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0};

    CD3DX12_ROOT_PARAMETER rootParam;
    rootParam.InitAsDescriptorTable(1, &descritptorRange);

    CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC rootSignatureDesc{
        1, &rootParam, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};

    ComPtr<ID3DBlob> blob;
    ComPtr<ID3DBlob> errorBlob;

    THROW_IF_FAILED(
        D3D12SerializeVersionedRootSignature(&rootSignatureDesc, blob.GetAddressOf(), errorBlob.GetAddressOf()));

    THROW_IF_FAILED(get_d3d12device()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                                           IID_PPV_ARGS(m_rootSignature.GetAddressOf())));

    m_RTGraphicsCommandList->DispatchRays(const D3D12_DISPATCH_RAYS_DESC *pDesc)

        set_initialPipelineState(setupPipelineState());
}
RTRenderer::RTRenderer(HWND handle) : BaseRenderer(handle)
{
    (void)handle;
}
RTRenderer::RTRenderer(HWND handle, const Color &triangleColor) : BaseRenderer(handle)
{
    (void)handle;
    (void)triangleColor;
};