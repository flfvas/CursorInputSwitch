//这个版本中英文切换都需要点击鼠标, 移除了控制台窗口

#include <QApplication>
#include "inputswitcher.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    InputSwitcher switcher;

    return app.exec();
}
