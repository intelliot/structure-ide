#include "app/StructureApp.h"
#include "ui/MainWindow.h"

int main(int argc, char* argv[])
{
    StructureApp app(argc, argv);

    MainWindow window;
    window.resize(1500, 930);
    window.show();

    return app.exec();
}
