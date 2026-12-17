#pragma comment(lib, "D3D12.lib")
#pragma comment(lib, "DXGI.lib")

#include "utils.hpp"
#include <basetsd.h>
#include <cassert>
#include <climits>
#include <combaseapi.h>
#include <cstring>
#include <directx/d3d12.h>
#include <directx/d3d12sdklayers.h>
#include <directx/d3dcommon.h>
#include <directx/d3dx12_barriers.h>
#include <directx/d3dx12_core.h>
#include <directx/d3dx12_default.h>
#include <directx/d3dx12_root_signature.h>
#include <directx/d3dx12_state_object.h>
#include <directx/dxcore.h>
#include <directx/dxgiformat.h>
#include <directxmath.h>
#include <dxgi.h>
#include <dxgi1_2.h>
#include <dxgi1_3.h>
#include <dxgi1_4.h>
#include <memory>
#include <minwindef.h>
#include <synchapi.h>
#include <wil/resource.h>
#include <wil/result_macros.h>
#include <windows.h>
#include <winnt.h>
#include <wrl/client.h>

#include "ConstColorPS.h"
#include "ConstColorVS.h"

#include "Parsers/CRTSceneParser/Scene.hpp"

#define YREND_EXPORTS
#include "Renderer.h"

using Microsoft::WRL::ComPtr;

// NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables)
namespace
{
constexpr UINT swapChainBuffersN = 2;
constexpr FLOAT g_clearColor[4]{0.0, 0.0, 0.0, 1.0};
ComPtr<IDXGIFactory2> g_factory;
ComPtr<IDXGISwapChain3> g_swapChain;
ComPtr<ID3D12Device> g_device;
ComPtr<ID3D12CommandQueue> g_commandQueue;
ComPtr<ID3D12CommandAllocator> g_commandAllocator;
ComPtr<ID3D12GraphicsCommandList4> g_commandList;
ComPtr<ID3D12DescriptorHeap> g_rtvDescriptorHeap;
ComPtr<ID3D12DescriptorHeap> g_dsvDescriptorHeap;
ComPtr<ID3D12Fence> g_fence;
ComPtr<ID3D12RootSignature> g_rasterRootSignature;
ComPtr<ID3D12PipelineState> g_rasterPso;
ComPtr<ID3D12RootSignature> g_RtRootSignature;
ComPtr<ID3D12PipelineState> g_RtPso;
ComPtr<ID3DBlob> g_rasterRootSignatureBlob;
ComPtr<ID3DBlob> g_rasterRootSignatureErrorBlob;
ComPtr<ID3D12Resource> g_vertexBuffer;
ComPtr<ID3D12Resource> g_indexBuffer;
ComPtr<ID3D12Resource> g_depthBuffer;
ComPtr<ID3D12Resource> g_viewMatrix;
wil::unique_event g_event;
// HWND g_windowHandle;
bool g_initialised = false;
UINT g_rtvDescriptorSize;
SIZE_T g_frameIdx = 0;
UINT g_width;
UINT g_height;
bool g_isRT = false;
DirectX::XMVECTOR g_cameraPos = DirectX::g_XMIdentityR3;
// float g_cameraPitchAngle;
// float g_cameraYawAngle;
DirectX::XMMATRIX g_worldToViewTransform = DirectX::XMMatrixIdentity();

std::unique_ptr<CRTSceneParser::Scene> g_scene;
} // namespace
// NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables)

void waitForGPU()
{
    UINT64 fenceValueBefore = g_fence->GetCompletedValue();
    UINT64 fenceValueAfter = fenceValueBefore + 1;

    g_commandQueue->Signal(g_fence.Get(), fenceValueAfter);

    if (g_fence->GetCompletedValue() == fenceValueBefore)
    {
        g_fence->SetEventOnCompletion(fenceValueAfter, g_event.get());
        const DWORD result = WaitForSingleObject(g_event.get(), 10000);
        if (result == WAIT_TIMEOUT)
        {
            throw std::runtime_error("Command queue fence timeout!");
        }
    }
}

void createCommandsInfrastructure()
{
    const D3D12_COMMAND_QUEUE_DESC commandQueueDesc{
        .Type = D3D12_COMMAND_LIST_TYPE_DIRECT,
        .Priority = D3D12_COMMAND_QUEUE_PRIORITY_HIGH,
        .Flags = D3D12_COMMAND_QUEUE_FLAG_NONE,
        .NodeMask = 0,
    };
    THROW_IF_FAILED(g_device->CreateCommandQueue(&commandQueueDesc, IID_PPV_ARGS(g_commandQueue.GetAddressOf())));
    THROW_IF_FAILED(g_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                     IID_PPV_ARGS(g_commandAllocator.GetAddressOf())));
    THROW_IF_FAILED(g_device->CreateCommandList(0,
                                                D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                g_commandAllocator.Get(),
                                                nullptr,
                                                IID_PPV_ARGS(g_commandList.GetAddressOf())));
    THROW_IF_FAILED(g_commandList->Close());
}

void createSwapChain(UINT width, UINT height, HWND windowHandle)
{
    const DXGI_SWAP_CHAIN_DESC1 swapChainDesc{
        .Width = width,
        .Height = height,
        .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
        .Stereo = FALSE,
        .SampleDesc = {.Count = 1, .Quality = 0},
        .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
        .BufferCount = swapChainBuffersN,
        .Scaling = DXGI_SCALING_NONE,
        .SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD,
        .AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED,
        .Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING,
    };

    // g_windowHandle = windowHandle;

    ComPtr<IDXGISwapChain1> swapChain;

    THROW_IF_FAILED(g_factory->CreateSwapChainForHwnd(g_commandQueue.Get(),
                                                      windowHandle,
                                                      &swapChainDesc,
                                                      nullptr,
                                                      nullptr,
                                                      swapChain.GetAddressOf()));

    THROW_IF_FAILED(swapChain.As(&g_swapChain));
}

void createSwapChainRtvDescriptor()
{
    const D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc{.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
                                                        .NumDescriptors = swapChainBuffersN,
                                                        .Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE,
                                                        .NodeMask = 0};
    THROW_IF_FAILED(
        g_device->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(g_rtvDescriptorHeap.GetAddressOf())));

    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvDescriptorHandle{g_rtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart()};

    for (unsigned int i = 0; i < swapChainBuffersN; ++i)
    {
        ComPtr<ID3D12Resource> buffer;
        THROW_IF_FAILED(g_swapChain->GetBuffer(i, IID_PPV_ARGS(buffer.GetAddressOf())));
        g_device->CreateRenderTargetView(buffer.Get(), nullptr, rtvDescriptorHandle);
        rtvDescriptorHandle.Offset(1, g_rtvDescriptorSize);
    }
}

void createDepthBuffer(UINT width, UINT height)
{
    const CD3DX12_HEAP_PROPERTIES heapProperties{D3D12_HEAP_TYPE_DEFAULT};
    CD3DX12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, width, height);
    resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    const CD3DX12_CLEAR_VALUE clearValue{DXGI_FORMAT_D32_FLOAT, 1.F, 0};
    THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
                                                      D3D12_HEAP_FLAG_NONE,
                                                      &resourceDesc,
                                                      D3D12_RESOURCE_STATE_DEPTH_WRITE,
                                                      &clearValue,
                                                      IID_PPV_ARGS(g_depthBuffer.GetAddressOf())));
    const D3D12_DESCRIPTOR_HEAP_DESC descHeap{
        .Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV,
        .NumDescriptors = 1,
        .Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE,
        .NodeMask = 0,
    };
    THROW_IF_FAILED(g_device->CreateDescriptorHeap(&descHeap, IID_PPV_ARGS(g_dsvDescriptorHeap.GetAddressOf())));
    const D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{
        .Format = DXGI_FORMAT_D32_FLOAT,
        .ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D,
        .Flags = D3D12_DSV_FLAG_NONE,
        .Texture2D = {.MipSlice = 0},
    };
    g_device->CreateDepthStencilView(g_depthBuffer.Get(),
                                     &dsvDesc,
                                     g_dsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart());
}

void createSwapChainAndDepthBuffer(UINT width, UINT height, HWND windowHandle)
{
    createSwapChain(width, height, windowHandle);
    createDepthBuffer(width, height);
}
// constexpr char ConstColorPS[] = R"(
// struct PSInput {
//   float4 position : SV_POSITION;
// };

// cbuffer RootConstants : register(b0) { int frameIdx; };

// float4 main(PSInput inputPixel) : SV_TARGET {
//   float4 redColor = float4(1.0, 0.0, 0.0, 1.0);
//   float4 purpleColor = float4(1.0, 0.0, 1.0, 1.0);

//   float step = (frameIdx % 10000) / 5000.0;
//   if (step > 1.0)
//     step = 2 - step;

//   return lerp(redColor, purpleColor, step);
// };

// )";

// constexpr char ConstColorVS[] = R"(
// struct VSInput {
//   float2 position : POSITION;
// };

// struct PSInput {
//   float4 position : SV_POSITION;
// };

// cbuffer RootConstants : register(b0) {
//   int frameIdx;
//   float2 cursorPos;
// };

// // cbuffer CursorConstants : register(b1) { float2 cursorPos; };

// PSInput main(VSInput inputVertex) {
//   float s, c;
//   sincos(frameIdx / 10000.0, s, c);
//   float2x2 rotationMatrix = float2x2(c, -s, s, c);
//   return PSInput(
//       float4(mul(inputVertex.position, rotationMatrix) + cursorPos, 0.0, 1.0));
// };
// )";

void createRasterRootSignature()
{
    enum
    {
        INLINE_CONSTANTS,
        VIEW_MATRIX,
        PARAMETERS_SIZE
    };
    CD3DX12_ROOT_PARAMETER rootParameters[PARAMETERS_SIZE];
    CD3DX12_ROOT_PARAMETER::InitAsConstants(rootParameters[INLINE_CONSTANTS], 7, INLINE_CONSTANTS);
    CD3DX12_ROOT_PARAMETER::InitAsConstantBufferView(rootParameters[VIEW_MATRIX], VIEW_MATRIX);

    const D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{
        .NumParameters = PARAMETERS_SIZE,
        .pParameters = rootParameters,
        .NumStaticSamplers = 0,
        .pStaticSamplers = nullptr,
        .Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT,
    };

    THROW_IF_FAILED(D3D12SerializeRootSignature(&rootSignatureDesc,
                                                D3D_ROOT_SIGNATURE_VERSION_1,
                                                g_rasterRootSignatureBlob.GetAddressOf(),
                                                g_rasterRootSignatureErrorBlob.GetAddressOf()));

    THROW_IF_FAILED(g_device->CreateRootSignature(0,
                                                  g_rasterRootSignatureBlob->GetBufferPointer(),
                                                  g_rasterRootSignatureBlob->GetBufferSize(),
                                                  IID_PPV_ARGS(g_rasterRootSignature.GetAddressOf())));
}

void createRasterPso()
{
    assert(g_rasterRootSignature.Get() != nullptr);
    // assert(vsShader.Get());
    // assert(psShader.Get());
    const D3D12_INPUT_ELEMENT_DESC inputElementDescs[] = {
        {
            .SemanticName = "POSITION",
            .SemanticIndex = 0,
            .Format = DXGI_FORMAT_R32G32B32_FLOAT,
            .InputSlot = 0,
            .AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT,
            .InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            .InstanceDataStepRate = 0,
        },
        {
            .SemanticName = "NORMAL",
            .SemanticIndex = 0,
            .Format = DXGI_FORMAT_R32G32B32_FLOAT,
            .InputSlot = 0,
            .AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT,
            .InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            .InstanceDataStepRate = 0,
        },
        {
            .SemanticName = "TEXCOORD",
            .SemanticIndex = 0,
            .Format = DXGI_FORMAT_R32G32B32_FLOAT,
            .InputSlot = 0,
            .AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT,
            .InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            .InstanceDataStepRate = 0,
        },
    };

    const D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {
        .pRootSignature = g_rasterRootSignature.Get(),
        .VS = CD3DX12_SHADER_BYTECODE(ConstColorVS, sizeof(ConstColorVS)),
        .PS = CD3DX12_SHADER_BYTECODE(ConstColorPS, sizeof(ConstColorPS)),
        .DS = {},
        .HS = {},
        .GS = {},
        .StreamOutput = {},
        .BlendState = CD3DX12_BLEND_DESC(CD3DX12_DEFAULT{}),
        .SampleMask = UINT_MAX,
        .RasterizerState = CD3DX12_RASTERIZER_DESC(CD3DX12_DEFAULT{}),
        .DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(CD3DX12_DEFAULT{}),
        .InputLayout = {.pInputElementDescs = inputElementDescs, .NumElements = 3},
        .IBStripCutValue = {},
        .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
        .NumRenderTargets = 1,
        .RTVFormats = {DXGI_FORMAT_R8G8B8A8_UNORM},
        .DSVFormat = DXGI_FORMAT_D32_FLOAT,
        .SampleDesc = {.Count = 1, .Quality = 0},
        .NodeMask = 0,
        .CachedPSO = {},
        .Flags = D3D12_PIPELINE_STATE_FLAG_NONE,
    };
    THROW_IF_FAILED(g_device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(g_rasterPso.GetAddressOf())));
}

void createRasterRootSignatureAndPipeline()
{
    // ShaderCompiler compiler;
    // compiler.setEntryPoint(L"main")
    //     .setTarget(L"vs_6_0")
    //     .setSource(ConstColorVS, sizeof(ConstColorVS) - 1)
    //     .addDebugInfo();
    // compiler.compile();
    // auto vsShader = compiler.getObject();
    // auto vsReflection = compiler.getReflection();

    // D3D12_SHADER_DESC vsShaderDesc;
    // vsReflection->GetDesc(&vsShaderDesc);

    // // CD3DX12_ROOT_PARAMETER rootParameter;
    // // rootParameter.InitAsConstants(3, 0);

    // std::vector<D3D12_ROOT_PARAMETER> rootParameters;

    // // std::vector<ComPtr<ID3D12ShaderReflectionConstantBuffer>> cbReflections{vsShaderDesc.ConstantBuffers};
    // for (UINT i = 0; i < vsShaderDesc.BoundResources; ++i)
    // {
    //     D3D12_SHADER_INPUT_BIND_DESC resourceBindingDesc;
    //     vsReflection->GetResourceBindingDesc(i, &resourceBindingDesc);
    //     switch (resourceBindingDesc.Type)
    //     {

    //     case D3D_SIT_CBUFFER:
    //         // CD3DX12_ROOT_PARAMETER rootParam;
    //         // resourceBindingDesc.
    //         // vsReflection->;
    //         // rootParam.InitAsConstants(resourceBindingDesc.NumSamples, UINT shaderRegister)
    //         // rootParameters.push_back(D3D12_ROOT_PARAMETER{});
    //         // rootParameters[]
    //         break;
    //     case D3D_SIT_TBUFFER:
    //     case D3D_SIT_TEXTURE:
    //     case D3D_SIT_SAMPLER:
    //     case D3D_SIT_UAV_RWTYPED:
    //     case D3D_SIT_STRUCTURED:
    //     case D3D_SIT_UAV_RWSTRUCTURED:
    //     case D3D_SIT_BYTEADDRESS:
    //     case D3D_SIT_UAV_RWBYTEADDRESS:
    //     case D3D_SIT_UAV_APPEND_STRUCTURED:
    //     case D3D_SIT_UAV_CONSUME_STRUCTURED:
    //     case D3D_SIT_UAV_RWSTRUCTURED_WITH_COUNTER:
    //     case D3D_SIT_RTACCELERATIONSTRUCTURE:
    //     case D3D_SIT_UAV_FEEDBACKTEXTURE:
    //         assert(false && "Not Implemented");
    //         break;
    //     default:
    //         std::unreachable();
    //     }
    // }

    // compiler.reset();
    // compiler.setEntryPoint(L"main")
    //     .setTarget(L"ps_6_0")
    //     .setSource(ConstColorPS, sizeof(ConstColorPS) - 1)
    //     .addDebugInfo();
    // compiler.compile();
    // auto psShader = compiler.getObject();
    // auto psReflection = compiler.getReflection();

    createRasterRootSignature();
    createRasterPso();
}

void createRtRootSignature()
{
}

void createRtPso()
{
}

void createRTRootSignatureAndPipeline()
{
    createRtRootSignature();
    createRtPso();
}

// void setupTriangleVertexBuffer()
// {
//     std::array<Vertex, 3> triangle = {
//         Vertex{0.0F, std::numbers::sqrt3_v<FLOAT> / 3.F, 0},
//         Vertex{0.5F, -std::numbers::sqrt3_v<FLOAT> / 6.F, 0},
//         Vertex{-0.5F, -std::numbers::sqrt3_v<FLOAT> / 6.F, 0},
//     };

//     ComPtr<ID3D12Resource> vertexBufferResourceUpload;
//     ComPtr<ID3D12Resource> indexBufferResourceUpload;
//     D3D12_HEAP_PROPERTIES heapProperties{
//         .Type = D3D12_HEAP_TYPE_UPLOAD,
//         .CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN,
//         .MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN,
//         .CreationNodeMask = 0,
//         .VisibleNodeMask = 0,
//     };
//     CD3DX12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(sizeof(triangle));
//     THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
//                                                       D3D12_HEAP_FLAG_NONE,
//                                                       &resourceDesc,
//                                                       D3D12_RESOURCE_STATE_GENERIC_READ,
//                                                       nullptr,
//                                                       IID_PPV_ARGS(vertexBufferResourceUpload.GetAddressOf())));
//     void *pData;
//     THROW_IF_FAILED(vertexBufferResourceUpload->Map(0, nullptr, reinterpret_cast<void **>(&pData)));
//     memcpy(pData, triangle.data(), sizeof(triangle));
//     vertexBufferResourceUpload->Unmap(0, nullptr);

//     heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
//     THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
//                                                       D3D12_HEAP_FLAG_NONE,
//                                                       &resourceDesc,
//                                                       D3D12_RESOURCE_STATE_COMMON,
//                                                       nullptr,
//                                                       IID_PPV_ARGS(g_vertexBuffer.GetAddressOf())));

//     std::array<WORD, 3> indecies = {0, 1, 2};
//     heapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;
//     resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(sizeof(indecies));
//     THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
//                                                       D3D12_HEAP_FLAG_NONE,
//                                                       &resourceDesc,
//                                                       D3D12_RESOURCE_STATE_GENERIC_READ,
//                                                       nullptr,
//                                                       IID_PPV_ARGS(indexBufferResourceUpload.GetAddressOf())));
//     THROW_IF_FAILED(indexBufferResourceUpload->Map(0, nullptr, reinterpret_cast<void **>(&pData)));
//     memcpy(pData, indecies.data(), sizeof(indecies));
//     indexBufferResourceUpload->Unmap(0, nullptr);

//     heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
//     THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
//                                                       D3D12_HEAP_FLAG_NONE,
//                                                       &resourceDesc,
//                                                       D3D12_RESOURCE_STATE_COMMON,
//                                                       nullptr,
//                                                       IID_PPV_ARGS(g_indexBuffer.GetAddressOf())));

//     THROW_IF_FAILED(g_commandAllocator->Reset());
//     THROW_IF_FAILED(g_commandList->Reset(g_commandAllocator.Get(), nullptr));

//     g_commandList->CopyBufferRegion(g_vertexBuffer.Get(), 0, vertexBufferResourceUpload.Get(), 0, sizeof(triangle));
//     g_commandList->CopyBufferRegion(g_indexBuffer.Get(), 0, indexBufferResourceUpload.Get(), 0, sizeof(indecies));

//     const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(g_vertexBuffer.Get(),
//                                                               D3D12_RESOURCE_STATE_COPY_DEST,
//                                                               D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
//     g_commandList->ResourceBarrier(1, &barrier);
//     THROW_IF_FAILED(g_commandList->Close());
//     auto *commandLists = reinterpret_cast<ID3D12CommandList *>(g_commandList.Get());
//     g_commandQueue->ExecuteCommandLists(1, &commandLists);
//     waitForGPU();
// }

void setupVertexBufferFromCrtScene()
{
    ComPtr<ID3D12Resource> vertexBufferResourceUpload;
    ComPtr<ID3D12Resource> indexBufferResourceUpload;
    D3D12_HEAP_PROPERTIES heapProperties{
        .Type = D3D12_HEAP_TYPE_UPLOAD,
        .CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN,
        .MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN,
        .CreationNodeMask = 0,
        .VisibleNodeMask = 0,
    };
    size_t verticesSizeInBytes = g_scene->vertices_.size() * sizeof(decltype(g_scene->vertices_)::value_type);
    CD3DX12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(verticesSizeInBytes);
    THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
                                                      D3D12_HEAP_FLAG_NONE,
                                                      &resourceDesc,
                                                      D3D12_RESOURCE_STATE_GENERIC_READ,
                                                      nullptr,
                                                      IID_PPV_ARGS(vertexBufferResourceUpload.GetAddressOf())));
    void *pData;
    THROW_IF_FAILED(vertexBufferResourceUpload->Map(0, nullptr, reinterpret_cast<void **>(&pData)));
    memcpy(pData, g_scene->vertices_.data(), verticesSizeInBytes);
    vertexBufferResourceUpload->Unmap(0, nullptr);

    heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
    THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
                                                      D3D12_HEAP_FLAG_NONE,
                                                      &resourceDesc,
                                                      D3D12_RESOURCE_STATE_COMMON,
                                                      nullptr,
                                                      IID_PPV_ARGS(g_vertexBuffer.GetAddressOf())));

    heapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;
    size_t indeciesSizeInBytes = g_scene->triangles_.size() * 3 * sizeof(WORD);
    resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(indeciesSizeInBytes);
    THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
                                                      D3D12_HEAP_FLAG_NONE,
                                                      &resourceDesc,
                                                      D3D12_RESOURCE_STATE_GENERIC_READ,
                                                      nullptr,
                                                      IID_PPV_ARGS(indexBufferResourceUpload.GetAddressOf())));
    THROW_IF_FAILED(indexBufferResourceUpload->Map(0, nullptr, reinterpret_cast<void **>(&pData)));
    WORD *indexData = reinterpret_cast<WORD *>(pData);
    for (size_t i = 0; i < g_scene->triangles_.size(); ++i)
    {
        indexData[i * 3 + 0] = static_cast<WORD>(g_scene->triangles_[i].id_vertex1_);
        indexData[i * 3 + 1] = static_cast<WORD>(g_scene->triangles_[i].id_vertex2_);
        indexData[i * 3 + 2] = static_cast<WORD>(g_scene->triangles_[i].id_vertex3_);
    }
    indexBufferResourceUpload->Unmap(0, nullptr);

    heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
    THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProperties,
                                                      D3D12_HEAP_FLAG_NONE,
                                                      &resourceDesc,
                                                      D3D12_RESOURCE_STATE_COMMON,
                                                      nullptr,
                                                      IID_PPV_ARGS(g_indexBuffer.GetAddressOf())));

    THROW_IF_FAILED(g_commandAllocator->Reset());
    THROW_IF_FAILED(g_commandList->Reset(g_commandAllocator.Get(), nullptr));

    g_commandList->CopyBufferRegion(g_vertexBuffer.Get(), 0, vertexBufferResourceUpload.Get(), 0, verticesSizeInBytes);
    g_commandList->CopyBufferRegion(g_indexBuffer.Get(), 0, indexBufferResourceUpload.Get(), 0, indeciesSizeInBytes);

    const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(g_vertexBuffer.Get(),
                                                              D3D12_RESOURCE_STATE_COPY_DEST,
                                                              D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
    g_commandList->ResourceBarrier(1, &barrier);
    THROW_IF_FAILED(g_commandList->Close());
    auto *commandLists = reinterpret_cast<ID3D12CommandList *>(g_commandList.Get());
    g_commandQueue->ExecuteCommandLists(1, &commandLists);
    waitForGPU();
}

void createCameraViewMatrixResource()
{
    const CD3DX12_HEAP_PROPERTIES heapProp{D3D12_HEAP_TYPE_UPLOAD};
    const auto resourceDesc{CD3DX12_RESOURCE_DESC::Buffer(sizeof(float) * 4 * 4)};
    THROW_IF_FAILED(g_device->CreateCommittedResource(&heapProp,
                                                      D3D12_HEAP_FLAG_NONE,
                                                      &resourceDesc,
                                                      D3D12_RESOURCE_STATE_GENERIC_READ,
                                                      nullptr,
                                                      IID_PPV_ARGS(g_viewMatrix.GetAddressOf())));
}

YREND_ERR_RSLT YREND_changeResolution(UINT width, UINT height)
{
    g_width = width;
    g_height = height;
    waitForGPU();

    g_swapChain->ResizeBuffers(swapChainBuffersN,
                               width,
                               height,
                               DXGI_FORMAT_R8G8B8A8_UNORM,
                               DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING);

    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvDescriptorHandle{g_rtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart()};

    for (unsigned int i = 0; i < swapChainBuffersN; ++i)
    {
        ComPtr<ID3D12Resource> buffer;
        THROW_IF_FAILED(g_swapChain->GetBuffer(i, IID_PPV_ARGS(buffer.GetAddressOf())));
        g_device->CreateRenderTargetView(buffer.Get(), nullptr, rtvDescriptorHandle);
        rtvDescriptorHandle.Offset(1, g_rtvDescriptorSize);
    }

    return YREND_ERR_RSLT::OK;
}

// void setWindowHandle(HWND handle)
// {
//     g_windowHandle = handle;
// }

YREND_ERR_RSLT YREND_setInputData(const char *inputVariableName,
                                  unsigned int strLength,
                                  unsigned char *data,
                                  unsigned int dataLength,
                                  unsigned int offset)
{
    (void)(inputVariableName);
    (void)(strLength);
    (void)(data);
    (void)(dataLength);
    (void)(offset);
    return YREND_ERR_RSLT::UNSPECIFIED;
    // static_assert(false, "not implemented");
}
YREND_ERR_RSLT YREND_setInputDataBool(const char *inputVariableName, unsigned int strLength, bool data)
{
    (void)(inputVariableName);
    (void)(strLength);
    (void)(data);
    return YREND_ERR_RSLT::UNSPECIFIED;
    // static_assert(false, "not implemented");
}

bool YREND_isInitialised()
{
    return g_initialised;
}

YREND_ERR_RSLT YREND_init(unsigned int width, unsigned int height, HWND windowHandle)
{
#ifdef _DEBUG
    constexpr UINT factoryDebugFlag = DXGI_CREATE_FACTORY_DEBUG;
    {
        ComPtr<ID3D12Debug> debugInterface;
        THROW_IF_FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(debugInterface.GetAddressOf())));
        debugInterface->EnableDebugLayer();
    }
#else
    constexpr UINT factoryDebugFlag = 0;
#endif

    g_width = width;
    g_height = height;
    // g_windowHandle = windowHandle;

    THROW_IF_FAILED(CreateDXGIFactory2(factoryDebugFlag, IID_PPV_ARGS(g_factory.GetAddressOf())));
    THROW_IF_FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(g_device.GetAddressOf())));

    g_rtvDescriptorSize = g_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    THROW_IF_FAILED(g_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(g_fence.GetAddressOf())));
    g_event.create();

    createCommandsInfrastructure();
    createSwapChainAndDepthBuffer(width, height, windowHandle);
    createSwapChainRtvDescriptor();
    createRasterRootSignatureAndPipeline();
    createCameraViewMatrixResource();
    // createRTRootSignatureAndPipeline();

    // setupTriangleVertexBuffer();
    YREND_loadCrtScene(R"(C:\Users\googhigg\Documents\Chaos-DXR\crt_scenes\dragon.crtscene)");
    setupVertexBufferFromCrtScene();

    g_initialised = true;
    return YREND_ERR_RSLT::OK;
}

YREND_ERR_RSLT renderRaster()
{
    ComPtr<ID3D12Resource> swapchainBuffer;

    THROW_IF_FAILED(g_commandAllocator->Reset());
    THROW_IF_FAILED(g_commandList->Reset(g_commandAllocator.Get(), g_rasterPso.Get()));

    const UINT bufferIdx = g_swapChain->GetCurrentBackBufferIndex();
    THROW_IF_FAILED(g_swapChain->GetBuffer(bufferIdx, IID_PPV_ARGS(swapchainBuffer.GetAddressOf())));
    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvDescriptorHandle{g_rtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart(),
                                                      static_cast<INT>(bufferIdx),
                                                      g_rtvDescriptorSize};

    auto dsvHandle = g_dsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
    g_commandList->OMSetRenderTargets(1, &rtvDescriptorHandle, TRUE, &dsvHandle);
    auto commonToRtTargetBarrier = CD3DX12_RESOURCE_BARRIER::Transition(swapchainBuffer.Get(),
                                                                        D3D12_RESOURCE_STATE_COMMON,
                                                                        D3D12_RESOURCE_STATE_RENDER_TARGET);
    g_commandList->ResourceBarrier(1, &commonToRtTargetBarrier);
    g_commandList->ClearRenderTargetView(rtvDescriptorHandle, g_clearColor, 0, nullptr);
    g_commandList->ClearDepthStencilView(g_dsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart(),
                                         D3D12_CLEAR_FLAG_DEPTH,
                                         1.F,
                                         0,
                                         0,
                                         nullptr);

    g_commandList->SetGraphicsRootSignature(g_rasterRootSignature.Get());
    g_commandList->SetGraphicsRoot32BitConstant(0, static_cast<UINT>(g_frameIdx), 0);
    DirectX::XMMATRIX *viewMatrix;
    g_viewMatrix->Map(0, nullptr, reinterpret_cast<void **>(&viewMatrix));
    // in hlsl, matrices are column first
    // in shader matricies will be interpreted transposed in relation to those here
    *viewMatrix = g_worldToViewTransform;
    auto translationVector = DirectX::XMVectorNegate(g_cameraPos);
    auto translationComponent = DirectX::XMVector3Transform(translationVector, *viewMatrix);
    viewMatrix->r[3] = translationComponent;

    g_viewMatrix->Unmap(0, nullptr);
    g_commandList->SetGraphicsRootConstantBufferView(1, g_viewMatrix->GetGPUVirtualAddress());
    // g_commandList->SetGraphicsRoot32BitConstants(0, 3, g_cameraTranslation, 1);
    // g_commandList->SetGraphicsRoot32BitConstants(0, 2, TEMPORARY_FRAMEDATA.cursorPos, 1);

    g_commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    const D3D12_VERTEX_BUFFER_VIEW vertexBufferView{
        .BufferLocation = g_vertexBuffer->GetGPUVirtualAddress(),
        .SizeInBytes = static_cast<UINT>(g_scene->vertices_.size() * sizeof(decltype(g_scene->vertices_)::value_type)),
        .StrideInBytes = sizeof(decltype(g_scene->vertices_)::value_type),
    };
    g_commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

    const D3D12_INDEX_BUFFER_VIEW indexBufferView{
        .BufferLocation = g_indexBuffer->GetGPUVirtualAddress(),
        .SizeInBytes = static_cast<UINT>(3 * g_scene->triangles_.size() * sizeof(WORD)),
        .Format = DXGI_FORMAT_R16_UINT,
    };
    g_commandList->IASetIndexBuffer(&indexBufferView);

    const CD3DX12_VIEWPORT viewport(0.F, 0.F, static_cast<FLOAT>(g_width), static_cast<FLOAT>(g_height), 0.F, 1.F);
    const CD3DX12_RECT rect(0, 0, static_cast<LONG>(g_width), static_cast<LONG>(g_height));

    g_commandList->RSSetViewports(1, &viewport);
    g_commandList->RSSetScissorRects(1, &rect);

    g_commandList->DrawIndexedInstanced(static_cast<UINT>(g_scene->triangles_.size() * 3), 1, 0, 0, 0);

    auto rtToPresentBarrier = CD3DX12_RESOURCE_BARRIER::Transition(swapchainBuffer.Get(),
                                                                   D3D12_RESOURCE_STATE_RENDER_TARGET,
                                                                   D3D12_RESOURCE_STATE_PRESENT);

    g_commandList->ResourceBarrier(1, &rtToPresentBarrier);
    THROW_IF_FAILED(g_commandList->Close());

    auto commandList = reinterpret_cast<ID3D12CommandList *const *>(g_commandList.GetAddressOf());

    g_commandQueue->ExecuteCommandLists(1, commandList);

    waitForGPU();

    THROW_IF_FAILED(g_swapChain->Present(0, DXGI_PRESENT_ALLOW_TEARING));

    ++g_frameIdx;

    return YREND_ERR_RSLT::OK;
}

YREND_ERR_RSLT YREND_render()
{
    return renderRaster();
};
void YREND_release()
{
    waitForGPU();
    g_factory.Reset();
    g_swapChain.Reset();
    g_device.Reset();
    g_commandQueue.Reset();
    g_commandAllocator.Reset();
    g_commandList.Reset();
    g_rtvDescriptorHeap.Reset();
    g_dsvDescriptorHeap.Reset();
    g_fence.Reset();
    g_rasterRootSignature.Reset();
    g_rasterPso.Reset();
    g_RtRootSignature.Reset();
    g_RtPso.Reset();
    g_rasterRootSignatureBlob.Reset();
    g_rasterRootSignatureErrorBlob.Reset();
    g_vertexBuffer.Reset();
    g_indexBuffer.Reset();
    g_depthBuffer.Reset();
    g_viewMatrix.Reset();
    g_initialised = false;
}
SIZE_T YREND_getFrameIdx()
{
    return g_frameIdx;
};

YREND_ERR_RSLT YREND_loadCrtScene(const char *filename)
{
    if (g_scene != nullptr)
    {
        g_scene.reset();
    }
    g_scene = std::make_unique<CRTSceneParser::Scene>(CRTSceneParser::Scene::loadScene(filename));
    return YREND_ERR_RSLT::UNSPECIFIED;
}

void YREND_TEMPORARY_moveCamera(const float direction[3], _Out_opt_ float newPosition[3])
{
    auto tmp1 = DirectX::XMLoadFloat3(reinterpret_cast<const DirectX::XMFLOAT3 *>(direction));
    auto delta = DirectX::XMVector3Transform(tmp1, DirectX::XMMatrixTranspose(g_worldToViewTransform));
    g_cameraPos = DirectX::XMVectorAdd(g_cameraPos, delta);
    g_cameraPos = DirectX::XMVectorSetW(g_cameraPos, 1.f);
    if (newPosition)
    {
        DirectX::XMStoreFloat3(reinterpret_cast<DirectX::XMFLOAT3 *>(newPosition), g_cameraPos);
    }
}

void YREND_TEMPORARY_setCameraPosition(float position[3])
{
    g_cameraPos = DirectX::XMLoadFloat3(reinterpret_cast<const DirectX::XMFLOAT3 *>(position));
}

void YREND_TEMPORARY_setCameraOrientation(float pitchAngle, float yawAngle)
{
    // TODO: check if this gets optimised in release builds
    auto pitch = DirectX::XMMatrixRotationX(pitchAngle);
    auto yaw = DirectX::XMMatrixRotationY(yawAngle);
    g_worldToViewTransform = DirectX::XMMatrixMultiply(yaw, pitch);
}