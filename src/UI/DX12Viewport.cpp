#include "DX12Viewport.hpp"
#include "RendererModuleHandler.hpp"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <debugapi.h>
#include <fileapi.h>
#include <libloaderapi.h>
#include <minwinbase.h>
#include <minwindef.h>
#include <mutex>
#include <qevent.h>
#include <qnamespace.h>
#include <qtimer.h>
#include <shared_mutex>
#include <windef.h>
#include <winnt.h>

#define RETURN_IF_NO_RENDERER()                                                                                        \
    {                                                                                                                  \
        if (!rendererModuleHandler.isModuleLoaded())                                                                   \
        {                                                                                                              \
            return;                                                                                                    \
        }                                                                                                              \
    }
#define RETURN_VALUE_IF_NO_RENDERER(x)                                                                                 \
    {                                                                                                                  \
        if (!rendererModuleHandler.isModuleLoaded())                                                                   \
        {                                                                                                              \
            return x;                                                                                                  \
        }                                                                                                              \
    }

const auto &rendererModuleHandler = RendererModuleHandler::getInstance();

void DX12Viewport::updateRendererInput()
{
    constexpr auto multiplier = 0.001F;
    float cameraPositionChange[3]{0, 0, 0};
    // Left Hand rules
    // if (m_keysDown.contains(Qt::Key_A))
    /*
     * VK_0 - VK_9 are the same as ASCII '0' - '9' (0x30 - 0x39)
     * 0x3A - 0x40 : unassigned
     * VK_A - VK_Z are the same as ASCII 'A' - 'Z' (0x41 - 0x5A)
     */
    if (m_keysDown['A'])
    {
        cameraPositionChange[0] -= multiplier;
    }
    if (m_keysDown['D'])
    {
        cameraPositionChange[0] += multiplier;
    }
    if (m_keysDown[VK_SHIFT])
    {
        cameraPositionChange[1] -= multiplier;
    }
    if (m_keysDown[VK_SPACE])
    {
        cameraPositionChange[1] += multiplier;
    }
    if (m_keysDown['W'])
    {
        cameraPositionChange[2] += multiplier;
    }
    if (m_keysDown['S'])
    {
        cameraPositionChange[2] -= multiplier;
    }
    // qDebug() << cameraPos << '\n';
    rendererModuleHandler.pYREND_TEMPORARY_moveCamera(cameraPositionChange, cameraPos.data());
    constexpr float mouseModifier = .001F;
    rendererModuleHandler.pYREND_TEMPORARY_setCameraOrientation(m_pitch * mouseModifier, m_yaw * mouseModifier);
}

void DX12Viewport::resizeEvent(QResizeEvent *ev)
{
    RETURN_IF_NO_RENDERER()
    if (!rendererModuleHandler.pYREND_isInitialised())
    {
        return;
    }
    m_running = false;
    {
        std::scoped_lock lock{m_renderThreadMutex};
        rendererModuleHandler.pYREND_changeResolution(ev->size().width(), ev->size().height());
    }
    m_running = true;
    m_cvRendererShouldRun.notify_all();
}

void DX12Viewport::mouseMoveEvent(QMouseEvent *ev)
{
    RETURN_IF_NO_RENDERER()
    if (mousePressed)
    {
        // m_renderer.setInputDataFloat("ShaderPS_cursorPos", strlen("ShaderPS_cursorPos"),
        //                              (ev->pos().x() / static_cast<FLOAT>(width())) * 2 - 1);
        // m_renderer.setInputDataFloat("ShaderPS_cursorPos", strlen("ShaderPS_cursorPos"),
        //                              1 - (ev->pos().y() / static_cast<FLOAT>(height())) * 2);
        // frameData.cursorPos = {
        //     (ev->pos().x() / static_cast<FLOAT>(width())) * 2 - 1,
        //     1 - (ev->pos().y() / static_cast<FLOAT>(height())) * 2,
        // };
        // frameData.cursorPos[0] = (ev->pos().x() / static_cast<FLOAT>(width())) * 2 - 1;
        // frameData.cursorPos[1] = 1 - (ev->pos().y() / static_cast<FLOAT>(height())) * 2;
        auto deltaCursorPos = ev->pos() - lastMousePos;
        m_yaw += deltaCursorPos.x();
        m_pitch += deltaCursorPos.y();
        lastMousePos = ev->pos();
    }
}

void DX12Viewport::mousePressEvent(QMouseEvent *ev)
{
    mousePressed = true;
    lastMousePos = ev->pos();
    // frameData.cursorPos = {
    //     (ev->pos().x() / static_cast<FLOAT>(width())) * 2 - 1,
    //     1 - (ev->pos().y() / static_cast<FLOAT>(height())) * 2,
    // };
}
void DX12Viewport::mouseReleaseEvent(QMouseEvent *)
{
    mousePressed = false;
}

void DX12Viewport::keyPressEvent(QKeyEvent *e)
{
    if (e->isAutoRepeat())
    {
        return;
    }
    m_keysDown.set(e->nativeVirtualKey());
}

void DX12Viewport::keyReleaseEvent(QKeyEvent *e)
{
    if (e->isAutoRepeat())
    {
        return;
    }
    m_keysDown.clear(e->nativeVirtualKey());
}

void DX12Viewport::exposeEvent(QExposeEvent *)
{
    RETURN_IF_NO_RENDERER()
    if (m_stopRendering)
    {
        return;
    }
    if (isExposed() && rendererModuleHandler.isModuleLoaded() && !rendererModuleHandler.pYREND_isInitialised())
    {
        if (!size().isEmpty())
        {
            rendererModuleHandler.pYREND_init(width(), height(), reinterpret_cast<HWND>(winId()));
            m_running = true;
            std::thread tmpRenderThread{[this]() {
                SetThreadDescription(GetCurrentThread(), L"D3D12 Render Thread");
                while (true)
                {
                    std::unique_lock lock{m_renderThreadMutex};
                    m_cvRendererShouldRun.wait(lock, [this]() { return m_running || m_stopRendering; });
                    if (m_stopRendering)
                    {
                        break;
                    }
                    updateRendererInput();
                    rendererModuleHandler.pYREND_render();
                }
            }};
            m_renderThread = std::move(tmpRenderThread);
        }
    }

    if (isExposed() && !m_running)
    {
        resume();
    }

    if (!isExposed() && m_running)
    {
        pause();
    }

    // // always render a frame on exposeEvent() (when exposed) in order to update
    // // immediately on window resize.
    // if (isExposed() && !surfaceSize.isEmpty())
    //     render();
}

bool DX12Viewport::event(QEvent *ev)
{
    if (!rendererModuleHandler.isModuleLoaded())
    {
        return QWindow::event(ev);
    }
    qDebug() << ev->type();
    if (ev->type() == QEvent::Type::PlatformSurface)
    {
        switch (dynamic_cast<QPlatformSurfaceEvent *>(ev)->surfaceEventType())
        {
        case QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed: {
            std::scoped_lock lock{m_renderThreadMutex};
            m_stopRendering = true;
        }
            m_renderThread.join();
            rendererModuleHandler.pYREND_release();
            return true;
        default:
        }
    }
    ev->type();
    if (ev->type() == QEvent::Expose)
    {
        // DebugBreak();
    }
    return QWindow::event(ev);
}

DX12Viewport::DX12Viewport() : updateImageTimer(new QTimer(this)), updateFpsTimer(new QTimer(this))
{
    QObject::connect(
        updateFpsTimer,
        &QTimer::timeout,
        this,
        [this]() {
            if (m_running)
            {
                auto currentFrameIdx = rendererModuleHandler.pYREND_getFrameIdx();
                currentFPS = currentFrameIdx - sampledFrameIndecies[frameSampleN];
                averageFpsBuffer.push(currentFPS);
                sampledFrameIndecies[frameSampleN] = currentFrameIdx;
                averageFPS = averageFpsBuffer.average();
                ++frameSampleN;
                if (frameSampleN == 20)
                {
                    frameSampleN = 0;
                }
            }
        },
        Qt::DirectConnection);
    updateFpsTimer->start(50);
}

SIZE_T DX12Viewport::getFPS() const
{
    return currentFPS;
}
UINT DX12Viewport::getAverageFPS() const
{
    return averageFPS;
}

void DX12Viewport::pause()
{
    RETURN_IF_NO_RENDERER();
    if (!m_running || m_stopRendering)
    {
        return;
    }
    m_running = false;
    {
        std::scoped_lock lock(m_renderThreadMutex);
    }
}

void DX12Viewport::resume()
{
    RETURN_IF_NO_RENDERER();
    if (m_running || m_stopRendering)
    {
        return;
    }
    m_running = true;
    m_cvRendererShouldRun.notify_all();
}

void DX12Viewport::stop()
{
    RETURN_IF_NO_RENDERER();
    m_running = false;
    {
        std::scoped_lock lock{m_renderThreadMutex};
        m_stopRendering = true;
        rendererModuleHandler.pYREND_release();
    }
    m_cvRendererShouldRun.notify_all();
    m_renderThread.join();
    currentFPS = 0;
    averageFPS = 0;
    for (size_t &sampledFrameIndecie : sampledFrameIndecies)
    {
        sampledFrameIndecie = 0;
    }
    frameSampleN = 0;
}

void DX12Viewport::start()
{
    m_stopRendering = false;
    rendererModuleHandler.pYREND_init(width(), height(), reinterpret_cast<HWND>(winId()));
    rendererModuleHandler.pYREND_TEMPORARY_moveCamera(cameraPos.data(), nullptr);
    m_running = true;
    std::thread tmpRenderThread{[this]() {
        while (true)
        {
            std::unique_lock lock{m_renderThreadMutex};
            m_cvRendererShouldRun.wait(lock, [this]() { return m_running || m_stopRendering; });
            if (m_stopRendering)
            {
                break;
            }
            updateRendererInput();
            rendererModuleHandler.pYREND_render();
        }
    }};
    m_renderThread = std::move(tmpRenderThread);
}

bool DX12Viewport::loadCRTSceneFile(const char *filename)
{
    assert(filename);
    RETURN_VALUE_IF_NO_RENDERER(false);
    if (m_running || !rendererModuleHandler.pYREND_isInitialised())
    {
        return false;
    }
    rendererModuleHandler.pYREND_loadCrtScene(filename);
    return true;
}