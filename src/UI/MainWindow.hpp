#include "UI/DX12Viewport.hpp"
#include <qmainwindow.h>

class MainWindow : public QMainWindow
{
    DX12Viewport viewPort;
    QWidget *viewPortContainer;
    QLabel *fpsMeter;
    QTimer *updateFpsTimer;

  public:
    MainWindow(QWidget *parent = nullptr);
    void resizeEvent(QResizeEvent *event) override;
};