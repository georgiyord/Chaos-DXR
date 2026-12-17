#include "Renderer.h"
#include <windows.h>

class RendererModuleHandler
{
    HMODULE m_rendererLibModule = nullptr;

    RendererModuleHandler() = default;

    void nullifyAddresses()
    {
        m_rendererLibModule = nullptr;
        pYREND_changeResolution = nullptr;
        pYREND_init = nullptr;
        pYREND_render = nullptr;
        pYREND_release = nullptr;
        pYREND_getFrameIdx = nullptr;
        pYREND_isInitialised = nullptr;
        pYREND_loadCrtScene = nullptr;
        pYREND_TEMPORARY_setCameraPosition = nullptr;
        pYREND_TEMPORARY_setCameraOrientation = nullptr;
    }

  public:
    RendererModuleHandler(const RendererModuleHandler &) = delete;
    RendererModuleHandler(RendererModuleHandler &&) = delete;
    RendererModuleHandler &operator=(const RendererModuleHandler &) = delete;
    RendererModuleHandler &operator=(RendererModuleHandler &&) = delete;

    decltype(&YREND_changeResolution) pYREND_changeResolution = nullptr;
    decltype(&YREND_init) pYREND_init = nullptr;
    decltype(&YREND_render) pYREND_render = nullptr;
    decltype(&YREND_release) pYREND_release = nullptr;
    decltype(&YREND_getFrameIdx) pYREND_getFrameIdx = nullptr;
    decltype(&YREND_isInitialised) pYREND_isInitialised = nullptr;
    decltype(&YREND_loadCrtScene) pYREND_loadCrtScene = nullptr;
    decltype(&YREND_TEMPORARY_moveCamera) pYREND_TEMPORARY_moveCamera = nullptr;
    decltype(&YREND_TEMPORARY_setCameraPosition) pYREND_TEMPORARY_setCameraPosition = nullptr;
    decltype(&YREND_TEMPORARY_setCameraOrientation) pYREND_TEMPORARY_setCameraOrientation = nullptr;

    static RendererModuleHandler &getInstance() noexcept
    {
        static RendererModuleHandler handler;
        return handler;
    }

    bool tryLoadRendererLib()
    {
        WCHAR path[MAX_PATH];
        UINT readLength = GetFullPathNameW(L"YellowRendererLib.dll", MAX_PATH, path, nullptr);
        if (readLength > MAX_PATH || readLength == 0)
        {
            return false;
        }
        m_rendererLibModule = LoadLibraryW(path);
        if (!m_rendererLibModule)
        {
            return false;
        }
        pYREND_changeResolution = reinterpret_cast<decltype(&YREND_changeResolution)>(
            GetProcAddress(m_rendererLibModule, "YREND_changeResolution"));
        pYREND_init = reinterpret_cast<decltype(&YREND_init)>(GetProcAddress(m_rendererLibModule, "YREND_init"));
        pYREND_render = reinterpret_cast<decltype(&YREND_render)>(GetProcAddress(m_rendererLibModule, "YREND_render"));
        pYREND_release =
            reinterpret_cast<decltype(&YREND_release)>(GetProcAddress(m_rendererLibModule, "YREND_release"));
        pYREND_getFrameIdx =
            reinterpret_cast<decltype(&YREND_getFrameIdx)>(GetProcAddress(m_rendererLibModule, "YREND_getFrameIdx"));
        pYREND_isInitialised = reinterpret_cast<decltype(&YREND_isInitialised)>(
            GetProcAddress(m_rendererLibModule, "YREND_isInitialised"));
        pYREND_loadCrtScene =
            reinterpret_cast<decltype(&YREND_loadCrtScene)>(GetProcAddress(m_rendererLibModule, "YREND_loadCrtScene"));
        pYREND_TEMPORARY_moveCamera = reinterpret_cast<decltype(&YREND_TEMPORARY_moveCamera)>(
            GetProcAddress(m_rendererLibModule, "YREND_TEMPORARY_moveCamera"));
        pYREND_TEMPORARY_setCameraPosition = reinterpret_cast<decltype(&YREND_TEMPORARY_setCameraPosition)>(
            GetProcAddress(m_rendererLibModule, "YREND_TEMPORARY_setCameraPosition"));
        pYREND_TEMPORARY_setCameraOrientation = reinterpret_cast<decltype(&YREND_TEMPORARY_setCameraOrientation)>(
            GetProcAddress(m_rendererLibModule, "YREND_TEMPORARY_setCameraOrientation"));
        if (pYREND_changeResolution == nullptr || pYREND_init == nullptr || pYREND_render == nullptr ||
            pYREND_release == nullptr || pYREND_getFrameIdx == nullptr || pYREND_isInitialised == nullptr ||
            pYREND_loadCrtScene == nullptr || pYREND_TEMPORARY_moveCamera == nullptr ||
            pYREND_TEMPORARY_setCameraPosition == nullptr || pYREND_TEMPORARY_setCameraOrientation == nullptr)
        {
            if (!FreeLibrary(m_rendererLibModule))
            {
                DebugBreak();
                ExitProcess(1);
            }
            nullifyAddresses();
            return false;
        }
        return true;
    }

    bool tryUnloadRendererLib()
    {
        if (!m_rendererLibModule)
        {
            return true;
        }
        auto result = FreeLibrary(m_rendererLibModule);
        if (result)
        {
            nullifyAddresses();
            return true;
        }
        return false;
    }

    bool tryReloadRendererLib()
    {
        return tryUnloadRendererLib() && tryLoadRendererLib();
    }

    [[nodiscard]] bool isModuleLoaded() const
    {
        return m_rendererLibModule != nullptr;
    }
};