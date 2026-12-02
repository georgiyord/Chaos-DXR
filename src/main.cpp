#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "D3D12.lib")
#pragma comment(lib, "RuntimeObject.lib") // winrt::com_ptr

#include "UI/App.hpp"

int main(int argc, char *argv[])
{
    App app(argc, argv);

    return app.exec();
}