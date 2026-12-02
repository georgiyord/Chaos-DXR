
#include "Renderers/TriangleRenderer/TriangleRenderer.hpp"
#include "utils.hpp"
#include <basetsd.h>
#include <qdebug.h>
#include <qevent.h>
#include <qwindow.h>

class DX12Viewport : public QWindow
{
    std::unique_ptr<TriangleRenderer> renderer{nullptr};
    // std::unique_ptr<MovingBarRenderer> renderer{nullptr};
    QImage m_renderedImage;
    QTimer *updateImageTimer;
    QTimer *updateFpsTimer;
    constexpr static UINT64 averageFpsBufferCapacity = 10;
    UINTRingBuffer<averageFpsBufferCapacity> averageFpsBuffer{};
    UINT averageFPS = 1;
    UINT currentFPS = 0;
    // HSVGradient gradientColor;
    RedGreenGradient gradientColor;
    FrameData frameData;
    bool mousePressed = false;

    constexpr static UINT CYCLE_DURATION = 1000;

  protected:
    void resizeEvent(QResizeEvent *ev) override;
    void mouseMoveEvent(QMouseEvent *ev) override;
    void mousePressEvent(QMouseEvent *ev) override;
    void mouseReleaseEvent(QMouseEvent *ev) override;
    bool event(QEvent *ev) override;

  public:
    DX12Viewport();
    [[nodiscard]] SIZE_T getFPS() const;
    [[nodiscard]] UINT getAverageFPS() const;
};