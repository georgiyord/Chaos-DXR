#include <d3d12shader.h>
#include <dxcapi.h>
#include <vector>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class ShaderCompiler
{
    ComPtr<IDxcCompilerArgs> m_dxcCompilerArgs;
    ComPtr<IDxcResult> m_dxcResult;
    ComPtr<IDxcBlobUtf8> m_errOut;
    DxcBuffer m_source{};
    LPCWSTR m_target = nullptr;
    LPCWSTR m_entryPoint = nullptr;
    std::vector<LPCWSTR> m_additionalArguments;

    bool m_configuring = true;

  public:
    ShaderCompiler();
    ShaderCompiler &setEntryPoint(LPCWSTR entryPoint);
    ShaderCompiler &setTarget(LPCWSTR target);
    ShaderCompiler &setSource(LPCVOID source, SIZE_T size, UINT encoding = DXC_CP_UTF8);
    ShaderCompiler &addDebugInfo();
    void compile();
    void reset();
    bool hasError();
    ComPtr<IDxcBlob> getObject();
    ComPtr<ID3D12ShaderReflection> getReflection();
};

// void compileShader(const DxcBuffer &shaderSrc, LPCWSTR target, ComPtr<IDxcBlob> &shaderObject)
// {
//     assert(shaderObject.Get() == nullptr);
//     if (!isInit)
//     {
//         compileShaderInit();
//         isInit = true;
//     }
//     THROW_IF_FAILED(
//         dxcUtils->BuildArguments(nullptr, L"main", target, nullptr, 0, nullptr, 0, dxcCompilerArgs.GetAddressOf()));
//     THROW_IF_FAILED(dxcCompiler->Compile(&shaderSrc,
//                                          dxcCompilerArgs->GetArguments(),
//                                          dxcCompilerArgs->GetCount(),
//                                          nullptr,
//                                          IID_PPV_ARGS(dxcResult.GetAddressOf())));

//     for (UINT32 i = 0; i < dxcResult->GetNumOutputs(); ++i)
//     {
//         DXC_OUT_KIND kind = dxcResult->GetOutputByIndex(i);
//         switch (kind)
//         {

//         case DXC_OUT_NONE:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_OBJECT:
//             THROW_IF_FAILED(dxcResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(shaderObject.GetAddressOf()),
//             nullptr)); std::println("Compiled a shader/library object"); break;
//         case DXC_OUT_ERRORS: {
//             ComPtr<IDxcBlobUtf8> errorBlob;
//             THROW_IF_FAILED(dxcResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(errorBlob.GetAddressOf()), nullptr));
//             if (errorBlob->GetStringLength() == 0)
//             {
//                 break;
//             }
//             std::println("{:.{}}", errorBlob->GetStringPointer(), errorBlob->GetStringLength());
//             DebugBreak();
//             ExitProcess(1);
//             break;
//         }
//         case DXC_OUT_PDB:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_SHADER_HASH:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_DISASSEMBLY:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_HLSL:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_TEXT:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_REFLECTION:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_ROOT_SIGNATURE:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_EXTRA_OUTPUTS:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_REMARKS:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_TIME_REPORT:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_TIME_TRACE:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_NUM_ENUMS:
//             assert(true && "Unhandled");
//             break;
//         case DXC_OUT_FORCE_DWORD:
//             assert(true && "Unhandled");
//             break;
//         default:
//             std::unreachable();
//         }
//     }
// }