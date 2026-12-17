
#include "Renderer.h"
#include "utils.hpp"
#include <basetsd.h>
#include <cstddef>
#include <mutex>
#include <qdebug.h>
#include <qevent.h>
#include <qset.h>
#include <qwindow.h>

class DX12Viewport : public QWindow
{
    // Renderer m_renderer;
    QTimer *updateImageTimer;
    QTimer *updateFpsTimer;
    constexpr static UINT64 averageFpsBufferCapacity = 50;
    UINTRingBuffer<averageFpsBufferCapacity> averageFpsBuffer{};
    UINT averageFPS = 0;
    UINT currentFPS = 0;
    SIZE_T sampledFrameIndecies[20]{};
    UINT frameSampleN = 0;
    FrameData frameData;
    bool mousePressed = false;
    std::thread m_renderThread;
    bool m_running = false;
    bool m_stopRendering = false;
    std::mutex m_renderThreadMutex;
    std::condition_variable m_cvRendererShouldRun;
    // QSet<int> m_keysDown;
    // https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
    // assuming maximum size 0xff
    AtomicBoolArray<0xff> m_keysDown;
    std::array<float, 3> cameraPos = {0, 0, 0};
    float m_pitch = 0;
    float m_yaw = 0;
    QPoint lastMousePos{};

    constexpr static UINT FPS_UPDATE_PERIOD = 100;

    void updateRendererInput();
    bool tryLoadRendererLib();
    bool unloadRendererLib();

  protected:
    void resizeEvent(QResizeEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void exposeEvent(QExposeEvent *) override;
    bool event(QEvent *ev) override;

  public:
    DX12Viewport();
    [[nodiscard]] SIZE_T getFPS() const;
    [[nodiscard]] UINT getAverageFPS() const;
    void pause();
    void resume();
    void stop();
    void start();
    bool loadCRTSceneFile(const char *);
};