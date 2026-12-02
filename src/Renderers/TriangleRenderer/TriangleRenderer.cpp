#include "TriangleRenderer.hpp"
#include "ConstColorPS.h"
#include "ConstColorVS.h"
#include "utils.hpp"
#include <Windows.h>
#include <basetsd.h>
#include <cmath>
#include <d3d12.h>
#include <directx/d3d12.h>
#include <directx/d3dcommon.h>
#include <directx/d3dx12.h>
#include <directx/d3dx12_barriers.h>
#include <directx/d3dx12_default.h>
#include <directx/d3dx12_root_signature.h>
#include <directx/dxgiformat.h>
#include <minwindef.h>
#include <numbers>
#include <rpcdcep.h>
#include <wil/result_macros.h>
#include <winrt/base.h>

// Triangle
constexpr Vertex tr_v0 = {0.0F, std::numbers::sqrt3_v<FLOAT> / 3.F};
constexpr Vertex tr_v1 = {0.5F, -std::numbers::sqrt3_v<FLOAT> / 6.F};
constexpr Vertex tr_v2 = {-0.5F, -std::numbers::sqrt3_v<FLOAT> / 6.F};
constexpr UINT nonCheckeredVertexCount = 3;

// Checker Pattern
constexpr UINT rows = 4;
constexpr UINT cols = 4;

constexpr UINT checkeredVertexCount = (rows * cols / 2) * 3 * 2;

void TriangleRenderer::resetVertexBuffer() noexcept
{
    m_vertexBuffer = nullptr;
    m_vertices = nullptr;
    m_verticesCount = 0;
    m_vertexBufferView = {};
}

void TriangleRenderer::createVertexBufferNonCheckered()
{
    m_verticesCount = nonCheckeredVertexCount;
    const CD3DX12_HEAP_PROPERTIES heapPropertiesUpload(D3D12_HEAP_TYPE_UPLOAD);
    const CD3DX12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(sizeof(Vertex) * m_verticesCount);
    winrt::com_ptr<ID3D12Resource> uploadHeap;

    THROW_IF_FAILED(get_d3d12device()->CreateCommittedResource(&heapPropertiesUpload, D3D12_HEAP_FLAG_NONE,
                                                               &resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ,
                                                               nullptr, IID_PPV_ARGS(uploadHeap.put())));
    THROW_IF_FAILED(uploadHeap->Map(0, nullptr, reinterpret_cast<void **>(&m_vertices)));

    m_vertices[0] = tr_v0;
    m_vertices[1] = tr_v1;
    m_vertices[2] = tr_v2;

    const CD3DX12_HEAP_PROPERTIES heapPropertiesGPU(D3D12_HEAP_TYPE_DEFAULT);

    THROW_IF_FAILED(get_d3d12device()->CreateCommittedResource(&heapPropertiesGPU, D3D12_HEAP_FLAG_NONE, &resourceDesc,
                                                               D3D12_RESOURCE_STATE_COMMON, nullptr,
                                                               IID_PPV_ARGS(m_vertexBuffer.put())));

    m_vertexBufferView.BufferLocation = m_vertexBuffer->GetGPUVirtualAddress();
    m_vertexBufferView.SizeInBytes = sizeof(Vertex) * m_verticesCount;
    m_vertexBufferView.StrideInBytes = sizeof(Vertex);

    THROW_IF_FAILED(get_commandAllocator()->Reset());
    THROW_IF_FAILED(get_graphicsCommandList()->Reset(get_commandAllocator().get(), nullptr));

    const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(m_vertexBuffer.get(), D3D12_RESOURCE_STATE_COPY_DEST,
                                                              D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

    get_graphicsCommandList()->CopyBufferRegion(m_vertexBuffer.get(), 0, uploadHeap.get(), 0,
                                                sizeof(Vertex) * m_verticesCount);
    get_graphicsCommandList()->ResourceBarrier(1, &barrier);
    get_graphicsCommandList()->Close();
    auto *commandLists = reinterpret_cast<ID3D12CommandList *>(get_graphicsCommandList().get());
    get_commandQueue()->ExecuteCommandLists(1, &commandLists);
    waitForGPU();
}

void TriangleRenderer::createVertexBufferCheckered()
{
    m_verticesCount = checkeredVertexCount;
    const CD3DX12_HEAP_PROPERTIES heapPropertiesUpload(D3D12_HEAP_TYPE_UPLOAD);
    const CD3DX12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(sizeof(Vertex) * m_verticesCount);
    winrt::com_ptr<ID3D12Resource> uploadHeap;

    THROW_IF_FAILED(get_d3d12device()->CreateCommittedResource(&heapPropertiesUpload, D3D12_HEAP_FLAG_NONE,
                                                               &resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ,
                                                               nullptr, IID_PPV_ARGS(uploadHeap.put())));
    THROW_IF_FAILED(uploadHeap->Map(0, nullptr, reinterpret_cast<void **>(&m_vertices)));

    SIZE_T vertIdx = 0;

    for (UINT i = 0; i < rows; ++i)
    {
        for (UINT j = 0; j < cols; ++j)
        {
            if ((i + j) % 2 == 0)
            {
                continue;
            }
            const FLOAT row0 = -1.0F + 2 * static_cast<FLOAT>(i) / static_cast<FLOAT>(rows);
            const FLOAT row1 = -1.0F + 2 * static_cast<FLOAT>(i + 1) / static_cast<FLOAT>(rows);
            const FLOAT col0 = -1.0F + 2 * static_cast<FLOAT>(j) / static_cast<FLOAT>(cols);
            const FLOAT col1 = -1.0F + 2 * static_cast<FLOAT>(j + 1) / static_cast<FLOAT>(cols);

            m_vertices[vertIdx++] = Vertex{row0, col0};
            m_vertices[vertIdx++] = Vertex{row1, col1};
            m_vertices[vertIdx++] = Vertex{row1, col0};
            m_vertices[vertIdx++] = Vertex{row0, col0};
            m_vertices[vertIdx++] = Vertex{row0, col1};
            m_vertices[vertIdx++] = Vertex{row1, col1};
        }
    }

    const CD3DX12_HEAP_PROPERTIES heapPropertiesGPU(D3D12_HEAP_TYPE_DEFAULT);

    THROW_IF_FAILED(get_d3d12device()->CreateCommittedResource(&heapPropertiesGPU, D3D12_HEAP_FLAG_NONE, &resourceDesc,
                                                               D3D12_RESOURCE_STATE_COMMON, nullptr,
                                                               IID_PPV_ARGS(m_vertexBuffer.put())));

    m_vertexBufferView.BufferLocation = m_vertexBuffer->GetGPUVirtualAddress();
    m_vertexBufferView.SizeInBytes = sizeof(Vertex) * m_verticesCount;
    m_vertexBufferView.StrideInBytes = sizeof(Vertex);

    THROW_IF_FAILED(get_commandAllocator()->Reset());
    THROW_IF_FAILED(get_graphicsCommandList()->Reset(get_commandAllocator().get(), nullptr));

    const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(m_vertexBuffer.get(), D3D12_RESOURCE_STATE_COPY_DEST,
                                                              D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

    get_graphicsCommandList()->CopyBufferRegion(m_vertexBuffer.get(), 0, uploadHeap.get(), 0,
                                                sizeof(Vertex) * m_verticesCount);
    get_graphicsCommandList()->ResourceBarrier(1, &barrier);
    get_graphicsCommandList()->Close();
    auto *commandLists = reinterpret_cast<ID3D12CommandList *>(get_graphicsCommandList().get());
    get_commandQueue()->ExecuteCommandLists(1, &commandLists);
    waitForGPU();
}

void TriangleRenderer::init()
{
    if (m_triangleCheckeredPattern)
    {
        createVertexBufferCheckered();
    }
    else
    {
        createVertexBufferNonCheckered();
    }

    CD3DX12_ROOT_PARAMETER rootParams;
    rootParams.InitAsConstants(3, 0);
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc{CD3DX12_DEFAULT{}};
    rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    rootSignatureDesc.NumParameters = 1;
    rootSignatureDesc.pParameters = &rootParams;

    winrt::com_ptr<ID3DBlob> blob;
    winrt::com_ptr<ID3DBlob> errorBlob;

    // THROW_IF_FAILED(D3D12SerializeVersionedRootSignature(&rootSignatureDesc, blob.put(), errorBlob.put()));
    THROW_IF_FAILED(
        D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1_0, blob.put(), errorBlob.put()));

    THROW_IF_FAILED(get_d3d12device()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                                           IID_PPV_ARGS(m_rootSignature.put())));

    set_initialPipelineState(setupPipelineState());
}

TriangleRenderer::TriangleRenderer(HWND handle) : Renderer(handle)
{
    init();
}
TriangleRenderer::TriangleRenderer(HWND handle, const Color &triangleColor)
    : Renderer(handle), m_triangleColor(triangleColor)
{
    init();
}

winrt::com_ptr<ID3D12PipelineState> TriangleRenderer::setupPipelineState()
{
    D3D12_INPUT_ELEMENT_DESC inputElementDescs = {
        .SemanticName = "POSITION",
        .SemanticIndex = 0,
        .Format = DXGI_FORMAT_R32G32_FLOAT,
        .InputSlot = 0,
        .AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT,
        .InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
        .InstanceDataStepRate = 0,
    };

    winrt::com_ptr<ID3D12PipelineState> pipelineState;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc{};
    pipelineStateDesc.pRootSignature = m_rootSignature.get();
    pipelineStateDesc.VS = CD3DX12_SHADER_BYTECODE(ConstColorVS, sizeof(ConstColorVS));
    pipelineStateDesc.PS = CD3DX12_SHADER_BYTECODE(ConstColorPS, sizeof(ConstColorPS));
    pipelineStateDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    pipelineStateDesc.SampleMask = UINT_MAX;
    pipelineStateDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    pipelineStateDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
    pipelineStateDesc.DepthStencilState.DepthEnable = FALSE;
    pipelineStateDesc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    pipelineStateDesc.InputLayout = {.pInputElementDescs = &inputElementDescs, .NumElements = 1};
    pipelineStateDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pipelineStateDesc.NumRenderTargets = 1;
    pipelineStateDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    pipelineStateDesc.SampleDesc = {.Count = 1, .Quality = 0};
    pipelineStateDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;

    THROW_IF_FAILED(
        get_d3d12device()->CreateGraphicsPipelineState(&pipelineStateDesc, IID_PPV_ARGS(pipelineState.put())));
    return pipelineState;
}

void TriangleRenderer::setupCommands(const FrameData &frameData)
{
    const CD3DX12_VIEWPORT viewport(0.F, 0.F, static_cast<FLOAT>(get_width()), static_cast<FLOAT>(get_height()), 0.F,
                                    0.F);
    const CD3DX12_RECT rect(0, 0, static_cast<LONG>(get_width()), static_cast<LONG>(get_height()));
    get_graphicsCommandList()->SetGraphicsRootSignature(m_rootSignature.get());
    get_graphicsCommandList()->SetGraphicsRoot32BitConstant(0, static_cast<UINT>(get_frameIdx()), 0);
    get_graphicsCommandList()->SetGraphicsRoot32BitConstants(0, 2, frameData.cursorPos.data(), 1);
    get_graphicsCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    get_graphicsCommandList()->IASetVertexBuffers(0, 1, &m_vertexBufferView);
    get_graphicsCommandList()->RSSetViewports(1, &viewport);
    get_graphicsCommandList()->RSSetScissorRects(1, &rect);
    get_graphicsCommandList()->DrawInstanced(m_verticesCount, 1, 0, 0);
}

void TriangleRenderer::setTriangleColor(const Color &color) noexcept
{
    m_triangleColor = color;
}
Color &TriangleRenderer::getTriangleColor() noexcept
{
    return m_triangleColor;
}

void TriangleRenderer::setTriangleTranslation(bool value) noexcept
{
    m_triangleTranslation = value;
}
void TriangleRenderer::setTriangleRotation(bool value) noexcept
{
    m_triangleRotation = value;
}
void TriangleRenderer::setTriangleCheckeredPattern(bool value)
{
    if (m_triangleCheckeredPattern == value)
    {
        return;
    }
    m_triangleCheckeredPattern = value;
    resetVertexBuffer();
    if (value)
    {
        createVertexBufferCheckered();
    }
    else
    {
        createVertexBufferNonCheckered();
    }
}