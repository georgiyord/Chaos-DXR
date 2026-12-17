#include "DX12Viewport.hpp"
#include <QMessageBox>
#include <qmainwindow.h>

class MainWindow : public QMainWindow
{
    DX12Viewport viewPort;
    QWidget *viewPortContainer;
    QLabel *fpsMeter;
    QTimer *updateFpsTimer;
    QAction *reloadRenderer;
    QAction *loadCRTScene;
    QMessageBox *reloadErrorMessage;

    void setupErrorMessageBox();

  public:
    MainWindow(QWidget *parent = nullptr);
    void resizeEvent(QResizeEvent *event) override;
};