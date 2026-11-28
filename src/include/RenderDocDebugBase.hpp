#ifndef USE_RENDERDOC
#define RENDERDOC_DEBUG_BASE_API_CLASS
#define RENDERDOC_EXPRESSION(expr)
#else
#pragma once

#define RENDERDOC_DEBUG_BASE_API_CLASS RenderDocDebugBase
#define RENDERDOC_EXPRESSION(expr) expr

#include <cassert>
#include <exception>
#include <iostream>
#include <renderdoc_app.h>
#include <wil/result.h>

class RenderDocDebugBase
{
    RENDERDOC_API_1_7_0 *m_renderdocAPI = nullptr;
    bool m_initialised = false;

  protected:
    RenderDocDebugBase()
    {
        HMODULE renderDocModule = GetModuleHandleW(RENDERDOC_LIB_PATH);
        if (renderDocModule == 0)
        {
            std::cerr << "Could not load renderdoc.dll\n!";
            return;
        }
        THROW_LAST_ERROR_IF_NULL(renderDocModule);
        pRENDERDOC_GetAPI RENDERDOC_GetAPI =
            reinterpret_cast<pRENDERDOC_GetAPI>(GetProcAddress(renderDocModule, "RENDERDOC_GetAPI"));
        if (RENDERDOC_GetAPI(eRENDERDOC_API_Version_1_7_0, reinterpret_cast<void **>(&m_renderdocAPI)) != 1)
        {
            throw std::exception("Windows failed to load library address for RENDERDOC_GetAPI!");
        }
        m_initialised = true;
        int major, minor, patch;
        m_renderdocAPI->GetAPIVersion(&major, &minor, &patch);
        std::cout << "RenderDoc API Version initialise: 1.7.0\n"
                  << "Max Version Supporte is " << major << '.' << minor << '.' << patch << '\n'
                  << std::flush;

        m_renderdocAPI->SetCaptureOptionU32(eRENDERDOC_Option_APIValidation, 1);
        m_renderdocAPI->SetCaptureOptionU32(eRENDERDOC_Option_CaptureCallstacks, 1);
        m_renderdocAPI->SetCaptureOptionU32(eRENDERDOC_Option_DelayForDebugger, 1);
    }

    [[nodiscard]] const RENDERDOC_API_1_7_0 *get_RenderDocAPI() const
    {
        return m_renderdocAPI;
    }
};

#endif