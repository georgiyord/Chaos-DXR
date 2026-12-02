
#include "UI/DX12Viewport.hpp"
#include <qevent.h>
#include <qtimer.h>

void DX12Viewport::resizeEvent(QResizeEvent *ev)
{
    QWindow::resizeEvent(ev);
    qDebug() << "QWindow size:" << ev->size();
    if (renderer)
    {
        renderer->changeResolution(width(), height());
    }
}

void DX12Viewport::mouseMoveEvent(QMouseEvent *ev)
{
    ev->accept();
    if (mousePressed)
    {
        frameData.cursorPos = {
            (ev->pos().x() / static_cast<FLOAT>(width())) * 2 - 1,
            1 - (ev->pos().y() / static_cast<FLOAT>(height())) * 2,
        };
    }
}

void DX12Viewport::mousePressEvent(QMouseEvent *ev)
{
    ev->accept();
    mousePressed = true;
    frameData.cursorPos = {
        (ev->pos().x() / static_cast<FLOAT>(width())) * 2 - 1,
        1 - (ev->pos().y() / static_cast<FLOAT>(height())) * 2,
    };
}
void DX12Viewport::mouseReleaseEvent(QMouseEvent *ev)
{
    ev->accept();
    mousePressed = false;
}

bool DX12Viewport::event(QEvent *ev)
{
    qDebug() << ev->type();
    if (ev->type() == QEvent::Type::PlatformSurface)
    {
        switch (dynamic_cast<QPlatformSurfaceEvent *>(ev)->surfaceEventType())
        {
        case QPlatformSurfaceEvent::SurfaceCreated:
            renderer = std::make_unique<TriangleRenderer>(reinterpret_cast<HWND>(winId()));
            // renderer->setTriangleTranslation(true);
            // renderer->setTriangleRotation(true);
            renderer->setTriangleCheckeredPattern(true);
            renderer->set_bgColor({0.0F, 0.5F, 0.0F, 1.F});
            break;
        case QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed:
            renderer->shutdown();
            renderer = nullptr;
            break;
        }
    }
    return QWindow::event(ev);
}

DX12Viewport::DX12Viewport() : updateImageTimer(new QTimer(this)), updateFpsTimer(new QTimer(this))
{
    QObject::connect(
        updateImageTimer, &QTimer::timeout, this,
        [this]() {
            if (renderer)
            {
                renderer->update();
                renderer->render(frameData);
            }
        },
        Qt::DirectConnection);
    updateImageTimer->start();
    QObject::connect(
        updateFpsTimer, &QTimer::timeout, this,
        [this]() {
            if (renderer)
            {
                static SIZE_T lastFrameIdx = 0;
                currentFPS = renderer->get_frameIdx() - lastFrameIdx;
                lastFrameIdx = renderer->get_frameIdx();
                averageFpsBuffer.push(currentFPS);
                averageFPS = averageFpsBuffer.average();
                gradientColor.updateDelta(1.F / averageFPS);
            }
        },
        Qt::DirectConnection);
    updateFpsTimer->start(1000);
}

SIZE_T DX12Viewport::getFPS() const
{
    return currentFPS;
}
UINT DX12Viewport::getAverageFPS() const
{
    return averageFPS;
}