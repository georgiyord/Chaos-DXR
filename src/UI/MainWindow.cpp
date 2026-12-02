#include "UI/MainWindow.hpp"
#include <qlabel.h>
#include <qstatusbar.h>
#include <qtimer.h>
#include <qwidget.h>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), viewPortContainer(QWidget::createWindowContainer(&viewPort, this)),
      fpsMeter(new QLabel(this)), updateFpsTimer(new QTimer(this))
{
    statusBar()->addPermanentWidget(fpsMeter);
    fpsMeter->setTextFormat(Qt::TextFormat::PlainText);
    QObject::connect(
        updateFpsTimer, &QTimer::timeout, this,
        [this]() {
            QString str{"FPS: "};
            str.append(QString::number(viewPort.getFPS()));
            str.append(" | Average FPS: ");
            str.append(QString::number(viewPort.getAverageFPS()));
            fpsMeter->setText(str);
        },
        Qt::DirectConnection);
    updateFpsTimer->start(1000);
    setCentralWidget(viewPortContainer);
    resize(1280, 720);
    show();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    qDebug() << "QWindow container size:" << viewPortContainer->size();
}