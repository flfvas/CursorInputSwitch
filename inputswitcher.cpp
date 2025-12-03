#include "inputswitcher.h"
#include <QApplication>
#include <QDebug>
#include <QMessageBox>
#include <Psapi.h>

#include <QStyle>
#include <QSystemTrayIcon>
#include <chrono>













InputSwitcher *InputSwitcher::instance = nullptr;

InputSwitcher::InputSwitcher(QObject *parent)
    : QObject(parent)
    , mouseHook(nullptr)
    , trayIcon(nullptr)
    , trayMenu(nullptr)
    , lastClickTime(0)
    , clickCount(0)
{
    instance = this;

    createTrayIcon();
    installMouseHook();
}

InputSwitcher::~InputSwitcher()
{
    uninstallMouseHook();

    if (trayIcon) {
        delete trayIcon;
    }
    if (trayMenu) {
        delete trayMenu;
    }
}

void InputSwitcher::createTrayIcon()
{
    // 创建系统托盘图标
    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setIcon(QApplication::style()->standardIcon(QStyle::SP_ComputerIcon));
    trayIcon->setToolTip("输入法自动切换\n箭头→自动英语\nI型+双击→中文");

    // 创建右键菜单
    trayMenu = new QMenu();
    QAction *quitAction = trayMenu->addAction("退出");
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);

    trayIcon->setContextMenu(trayMenu);
    trayIcon->show();

    // 显示启动消息
    trayIcon->showMessage(
        "输入法自动切换",
        "程序已启动\n箭头光标→自动切换英语\nI型光标+双击→切换中文\n排除: obsidian.exe, firefox.exe",
        QSystemTrayIcon::Information,
        3000);
}

void InputSwitcher::installMouseHook()
{
    mouseHook = SetWindowsHookEx(WH_MOUSE_LL, mouseProc, GetModuleHandle(nullptr), 0);

    if (!mouseHook) {
        QMessageBox::critical(nullptr, "错误", "无法安装鼠标钩子！");
        qApp->quit();
    }
}

void InputSwitcher::uninstallMouseHook()
{
    if (mouseHook) {
        UnhookWindowsHookEx(mouseHook);
        mouseHook = nullptr;
    }
}

LRESULT CALLBACK InputSwitcher::mouseProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0) {
        if (wParam == WM_MOUSEMOVE || wParam == WM_LBUTTONDOWN) {
            if (instance) {
                instance->handleMouseEvent(wParam);
            }
        }
    }

    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

void InputSwitcher::handleMouseEvent(WPARAM eventType)
{
    // 获取当前进程名
    QString processName = getCurrentProcessName();

    // 检查是否为排除的进程
    if (isExcludedProcess(processName)) {
        return;
    }

    // 获取光标类型
    int cursorType = getCursorType();

    static int lastCursorType = 0;

    // 箭头光标：鼠标移动时自动切换
    if (eventType == WM_MOUSEMOVE && cursorType == 32512) { // IDC_ARROW
        if (cursorType != lastCursorType) {
            switchToEnglish();
            lastCursorType = cursorType;
        }
    }
    // I型光标：双击鼠标左键时切换
    else if (eventType == WM_LBUTTONDOWN && cursorType == 32513) { // IDC_IBEAM
        // 获取当前时间（毫秒）
        auto now = std::chrono::steady_clock::now();
        auto currentTime = std::chrono::duration_cast<std::chrono::milliseconds>(
                               now.time_since_epoch()).count();

        // Windows 双击时间间隔（默认500ms）
        UINT doubleClickTime = GetDoubleClickTime();

        // 判断是否为双击
        if (currentTime - lastClickTime <= doubleClickTime) {
            clickCount++;
            if (clickCount >= 2) {
                switchToChinese();
                clickCount = 0;
            }
        } else {
            clickCount = 1;
        }

        lastClickTime = currentTime;
        lastCursorType = cursorType;
    }
    // 其他情况更新光标类型
    else if (eventType == WM_MOUSEMOVE && cursorType != lastCursorType) {
        lastCursorType = cursorType;
    }
}

QString InputSwitcher::getCurrentProcessName()
{
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) {
        return QString();
    }

    DWORD processId = 0;
    GetWindowThreadProcessId(hwnd, &processId);

    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (!hProcess) {
        return QString();
    }

    wchar_t processPath[MAX_PATH];
    DWORD size = MAX_PATH;

    if (QueryFullProcessImageNameW(hProcess, 0, processPath, &size)) {
        QString fullPath = QString::fromWCharArray(processPath);
        QString processName = fullPath.split('\\').last().toLower();
        CloseHandle(hProcess);
        return processName;
    }

    CloseHandle(hProcess);
    return QString();
}

bool InputSwitcher::isExcludedProcess(const QString &processName)
{
    static QStringList excludedProcesses = {"obsidian.exe", "firefox.exe"};
    return excludedProcesses.contains(processName.toLower());
}

int InputSwitcher::getCursorType()
{
    CURSORINFO cursorInfo;
    cursorInfo.cbSize = sizeof(CURSORINFO);

    if (!GetCursorInfo(&cursorInfo)) {
        return 0;
    }

    HCURSOR hCursor = cursorInfo.hCursor;
    HCURSOR hArrow = LoadCursor(nullptr, IDC_ARROW);
    HCURSOR hIBeam = LoadCursor(nullptr, IDC_IBEAM);

    if (hCursor == hArrow) {
        return 32512; // IDC_ARROW
    } else if (hCursor == hIBeam) {
        return 32513; // IDC_IBEAM
    }

    return 0;
}

void InputSwitcher::switchToEnglish()
{
    HWND hwnd = GetForegroundWindow();
    if (hwnd) {
        // 英语(美国) 键盘布局标识符
        HKL hkl = (HKL) 0x04090409;
        PostMessage(hwnd, WM_INPUTLANGCHANGEREQUEST, 0, (LPARAM) hkl);
    }
}

void InputSwitcher::switchToChinese()
{
    HWND hwnd = GetForegroundWindow();
    if (hwnd) {
        // 中文(简体) 键盘布局标识符
        HKL hkl = (HKL) 0x08040804;
        PostMessage(hwnd, WM_INPUTLANGCHANGEREQUEST, 0, (LPARAM) hkl);
    }
}
