//这个版本是切换为中文需要点击, 切换为英文不需要点击, 移除了黑窗
#include <QApplication>
#include "inputswitcher.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    InputSwitcher switcher;

    return app.exec();
}
