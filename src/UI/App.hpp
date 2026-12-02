#include "UI/MainWindow.hpp"
#include <qapplication.h>

class App : public QApplication
{
    MainWindow window;

  public:
    App(int argc, char *argv[]) : QApplication(argc, argv)
    {
    }
};