#include "MainWindow.hpp"
#include "RendererModuleHandler.hpp"
#include <debugapi.h>
#include <processthreadsapi.h>
#include <qaction.h>
#include <qfiledialog.h>
#include <qhashfunctions.h>
#include <qkeysequence.h>
#include <qlabel.h>
#include <qmessagebox.h>
#include <qobjectdefs.h>
#include <qstatusbar.h>
#include <qtimer.h>
#include <qwidget.h>
#include <utility>

void MainWindow::setupErrorMessageBox()
{
    reloadErrorMessage->setStandardButtons(QMessageBox::Ignore | QMessageBox::Retry | QMessageBox::Abort);
    reloadErrorMessage->setText("Renderer DLL Module failed to load!");
    reloadErrorMessage->setDefaultButton(QMessageBox::Retry);
    reloadErrorMessage->setEscapeButton(QMessageBox::Abort);
    reloadErrorMessage->setIcon(QMessageBox::Warning);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      viewPortContainer(QWidget::createWindowContainer(&viewPort, this)),
      fpsMeter(new QLabel(this)),
      updateFpsTimer(new QTimer(this)),
      reloadRenderer(new QAction("Reload Renderer", this)),
      loadCRTScene(new QAction("Load CRT Scene file", this)),
      reloadErrorMessage(new QMessageBox(this))
{
    setupErrorMessageBox();

    reloadRenderer->setShortcut(QKeySequence("Ctrl+R"));
    loadCRTScene->setShortcut(QKeySequence("Ctrl+O"));

    connect(reloadRenderer, &QAction::triggered, [this]() {
        viewPort.stop();
        bool shouldIgnore = false;
        while (!RendererModuleHandler::getInstance().tryReloadRendererLib())
        {
            auto result = reloadErrorMessage->exec();
            switch (result)
            {
            case QMessageBox::Abort:
                ExitProcess(1);
            case QMessageBox::Retry:
                continue;
            case QMessageBox::Ignore:
                shouldIgnore = true;
                break;
            default:
                std::unreachable();
            }
            if (shouldIgnore)
            {
                break;
            }
        }
        if (!shouldIgnore)
        {
            viewPort.start();
        }
    });
    connect(loadCRTScene, &QAction::triggered, [this]() {
        QString fileName =
            QFileDialog::getOpenFileName(this, tr("Open CRT Scene File"), nullptr, tr("CRT Scene (*.crtscene *.json)"));
        if (fileName.isEmpty())
        {
            return;
        }
        viewPort.pause();
        viewPort.loadCRTSceneFile(qPrintable(fileName));
        viewPort.resume();
    });
    while (!RendererModuleHandler::getInstance().tryLoadRendererLib())
    {
        auto result = reloadErrorMessage->exec();
        bool shouldIgnore = false;
        switch (result)
        {
        case QMessageBox::Abort:
            ExitProcess(1);
        case QMessageBox::Retry:
            continue;
        case QMessageBox::Ignore:
            shouldIgnore = true;
            break;
        default:
            std::unreachable();
        }
        if (shouldIgnore)
        {
            break;
        }
    }
    addAction(reloadRenderer);
    addAction(loadCRTScene);
    statusBar()->addPermanentWidget(fpsMeter);
    fpsMeter->setTextFormat(Qt::TextFormat::PlainText);
    QObject::connect(
        updateFpsTimer,
        &QTimer::timeout,
        this,
        [this]() {
            QString str{"FPS: "};
            str.append(QString::number(viewPort.getFPS()));
            str.append(" | Average FPS: ");
            str.append(QString::number(viewPort.getAverageFPS()));
            fpsMeter->setText(str);
        },
        Qt::DirectConnection);
    updateFpsTimer->start(50);
    setCentralWidget(viewPortContainer);
    resize(1280, 720);
    show();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    qDebug() << "QWindow container size:" << viewPortContainer->size();
}