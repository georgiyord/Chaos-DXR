#include "ShaderUtils.hpp"
#include <basetsd.h>
#include <cassert>
#include <combaseapi.h>
#include <debugapi.h>
#include <directx/d3d12shader.h>
#include <dxcapi.h>
#include <wil/result.h>
#include <winnt.h>
#include <wrl/client.h>

#pragma comment(lib, "dxcompiler.lib")

using Microsoft::WRL::ComPtr;

static ComPtr<IDxcCompiler3> dxcCompiler;
static ComPtr<IDxcUtils> dxcUtils;
static bool dxcInit = false;

ShaderCompiler::ShaderCompiler()
{
    if (!dxcInit)
    {
        THROW_IF_FAILED(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(dxcCompiler.GetAddressOf())));
        THROW_IF_FAILED(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(dxcUtils.GetAddressOf())));
        dxcInit = true;
    }
}

ShaderCompiler &ShaderCompiler::setEntryPoint(LPCWSTR entryPoint)
{
    assert(m_configuring);
    assert(entryPoint);
    if (!m_configuring)
    {
        throw;
    }
    m_entryPoint = entryPoint;
    return *this;
}

ShaderCompiler &ShaderCompiler::setTarget(LPCWSTR target)
{
    assert(m_configuring);
    assert(target);
    if (!m_configuring)
    {
        throw;
    }
    m_target = target;
    return *this;
}

ShaderCompiler &ShaderCompiler::setSource(LPCVOID source, SIZE_T size, UINT encoding)
{
    assert(m_configuring);
    assert(source);
    m_source = {.Ptr = source, .Size = size, .Encoding = encoding};
    return *this;
}

ShaderCompiler &ShaderCompiler::addDebugInfo()
{
    assert(m_configuring);
    m_additionalArguments.push_back(L"-Zi");
    m_additionalArguments.push_back(L"-O0");
    m_additionalArguments.push_back(L"-Qembed_debug");
    return *this;
}

void ShaderCompiler::compile()
{
    assert(m_configuring);
    assert(m_target);
    assert(m_entryPoint);
    assert(m_source.Ptr);
    THROW_IF_FAILED(dxcUtils->BuildArguments(nullptr,
                                             m_entryPoint,
                                             m_target,
                                             nullptr,
                                             0,
                                             nullptr,
                                             0,
                                             m_dxcCompilerArgs.GetAddressOf()));

    THROW_IF_FAILED(m_dxcCompilerArgs->AddArguments(m_additionalArguments.data(),
                                                    static_cast<UINT32>(m_additionalArguments.size())));

    THROW_IF_FAILED(dxcCompiler->Compile(&m_source,
                                         m_dxcCompilerArgs->GetArguments(),
                                         m_dxcCompilerArgs->GetCount(),
                                         nullptr,
                                         IID_PPV_ARGS(m_dxcResult.GetAddressOf())));
    m_configuring = false;
}

void ShaderCompiler::reset()
{
    assert(!m_configuring);
    m_dxcCompilerArgs.Reset();
    m_dxcResult.Reset();
    m_errOut.Reset();
    m_source = {};
    m_target = nullptr;
    m_entryPoint = nullptr;
    m_configuring = true;
    m_additionalArguments.clear();
}

bool ShaderCompiler::hasError()
{
    assert(!m_configuring);
    assert(m_dxcResult);
    auto hasErrOut = m_dxcResult->HasOutput(DXC_OUT_ERRORS);
    if (!hasErrOut)
    {
        return false;
    }
    THROW_IF_FAILED(m_dxcResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(m_errOut.GetAddressOf()), nullptr));
    return m_errOut->GetStringLength() != 0;
}

ComPtr<IDxcBlob> ShaderCompiler::getObject()
{
    assert(!m_configuring);
    ComPtr<IDxcBlob> object;
    THROW_IF_FAILED(m_dxcResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(object.GetAddressOf()), nullptr));
    return object;
}

ComPtr<ID3D12ShaderReflection> ShaderCompiler::getReflection()
{
    assert(!m_configuring);
    ComPtr<IDxcBlob> reflectionBlob;
    if (!m_dxcResult->HasOutput(DXC_OUT_REFLECTION))
    {
        DebugBreak();
    }
    THROW_IF_FAILED(m_dxcResult->GetOutput(DXC_OUT_REFLECTION, IID_PPV_ARGS(reflectionBlob.GetAddressOf()), nullptr));
    const DxcBuffer buf = {
        .Ptr = reflectionBlob->GetBufferPointer(),
        .Size = reflectionBlob->GetBufferSize(),
        .Encoding = 0,
    };
    ComPtr<ID3D12ShaderReflection> reflection;
    dxcUtils->CreateReflection(&buf, IID_PPV_ARGS(reflection.GetAddressOf()));
    return reflection;
}