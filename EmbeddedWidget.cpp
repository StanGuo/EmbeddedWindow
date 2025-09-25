#include "EmbeddedWidget.h"

#include <QApplication>
#include <QVBoxLayout>
#include <QTimer>
#include <QWindow>
#include <QMainWindow>
#include <QCommandLineParser>
#include <QProcess>
#include <QRegularExpression>
#include <QTextStream>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QWheelEvent>
#include <QMenu>
#include <QAction>
#include <QContextMenuEvent>

// Platform-specific includes
#ifdef Q_OS_WIN
#include <windows.h>
#include <tlhelp32.h>
#endif

#ifdef Q_OS_LINUX
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <unistd.h> // for getpid()
#include <dirent.h>
#include <fstream>
#include <sys/types.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>

// X11错误处理函数
int x11ErrorHandler(Display* display, XErrorEvent* error) {
    char errorText[256];
    XGetErrorText(display, error->error_code, errorText, sizeof(errorText));
    qDebug() << "X11 Error:" << errorText << "Request:" << error->request_code 
             << "Minor:" << error->minor_code << "Resource:" << error->resourceid;
    return 0; // 继续执行
}
#endif

EmbeddedWidget::EmbeddedWidget(QWidget *parent) : QWidget(parent), container(nullptr) {
    setLayout(new QVBoxLayout(this));
    layout()->setContentsMargins(0, 0, 0, 0);
}

EmbeddedWidget::~EmbeddedWidget() {}

void EmbeddedWidget::embedByPid(qint64 pid) {
    qDebug() << "Attempting to embed window for existing PID:" << pid;

    WId winId = findWindowByPid(pid);
    if (winId != 0) {
        qDebug() << "Found window ID:" << winId << "for PID:" << pid;
#ifdef Q_OS_LINUX
        debugX11WindowInfo(winId);  // 添加调试信息
#endif
        embedWindow(winId);
    } else {
        qDebug() << "Failed to find visible window for PID:" << pid << ". Ensure the process has a visible GUI window.";
        
        // 尝试使用wmctrl查找窗口
        QProcess wmctrl;
        wmctrl.start("wmctrl", QStringList() << "-l");
        if (wmctrl.waitForFinished(3000)) {
            QString output = wmctrl.readAllStandardOutput();
            qDebug() << "wmctrl output for reference:";
            qDebug() << output;
        }
    }
}

void EmbeddedWidget::embedByWindowId(WId windowId) {
    qDebug() << "Attempting to embed window directly by Window ID:" << windowId;
    
    if (windowId == 0) {
        qDebug() << "Invalid window ID: 0";
        return;
    }
    
    // 简化的验证 - 只做基本检查
#ifdef Q_OS_LINUX
    // 可选：使用wmctrl验证窗口是否存在
    QProcess wmctrl;
    wmctrl.start("wmctrl", QStringList() << "-l");
    if (wmctrl.waitForFinished(3000)) {
        QString output = wmctrl.readAllStandardOutput();
        QString hexId = QString::number(windowId, 16);
        qDebug() << "Linux: Checking if window" << hexId << "exists in wmctrl output";
        if (output.contains(hexId, Qt::CaseInsensitive)) {
            qDebug() << "Linux: Window found in wmctrl output, proceeding with embed";
        } else {
            qDebug() << "Linux: Window not found in wmctrl output, but attempting embed anyway";
        }
    }
#endif

    embedWindow(windowId);
}

qint64 EmbeddedWidget::findPidByName(const QString &processName)
{
    qDebug() << "Searching for PID of process:" << processName;

#ifdef Q_OS_WIN
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return -1;

    PROCESSENTRY32 entry;
    entry.dwSize = sizeof(PROCESSENTRY32);
    if (Process32First(snapshot, &entry)) {
        do {
            if (QString::fromWCharArray(entry.szExeFile).compare(processName, Qt::CaseInsensitive) == 0) {
                CloseHandle(snapshot);
                return entry.th32ProcessID;
            }
        } while (Process32Next(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return -1;
#endif

#ifdef Q_OS_LINUX
    DIR* dir = opendir("/proc");
    if (!dir) return -1;

    struct dirent* ent;
    while ((ent = readdir(dir)) != nullptr) {
        if (ent->d_type != DT_DIR) continue;

        QString pidStr = ent->d_name;
        bool ok;
        qint64 pid = pidStr.toLongLong(&ok);
        if (!ok) continue;

        std::ifstream commFile(QString("/proc/%1/comm").arg(pidStr).toStdString());
        std::string comm;
        std::getline(commFile, comm);
        if (QString::fromStdString(comm) == processName) {
            closedir(dir);
            return pid;
        }
    }
    closedir(dir);
    return -1;
#endif

    return -1; // Fallback for unsupported platforms
}

QList<EmbeddedWidget::ProcessWindowInfo> EmbeddedWidget::findProcessAndWindowByName(const QString& name) {
    QList<ProcessWindowInfo> results;
    
    qDebug() << "Searching for processes and windows matching name:" << name;
    
#ifdef Q_OS_LINUX
    // 首先获取所有进程
    QStringList processes = listAllProcesses();
    QSet<qint64> foundPids;
    
    // 查找匹配的进程
    for (const QString& process : processes) {
        if (process.contains(name, Qt::CaseInsensitive)) {
            // 解析PID
            QRegularExpression re("PID:\\s*(\\d+)");
            QRegularExpressionMatch match = re.match(process);
            if (match.hasMatch()) {
                bool ok;
                qint64 pid = match.captured(1).toLongLong(&ok);
                if (ok && !foundPids.contains(pid)) {
                    foundPids.insert(pid);
                    
                    // 查找对应的窗口
                    WId winId = findWindowByPid(pid);
                    if (winId != 0) {
                        ProcessWindowInfo info;
                        info.pid = pid;
                        info.windowId = winId;
                        info.processName = process;
                        
                        // 获取窗口标题
                        Display* display = XOpenDisplay(nullptr);
                        if (display) {
                            Window window = static_cast<Window>(winId);
                            char* windowName = nullptr;
                            if (XFetchName(display, window, &windowName) == Success && windowName) {
                                info.windowTitle = QString::fromUtf8(windowName);
                                XFree(windowName);
                            }
                            XCloseDisplay(display);
                        }
                        
                        results.append(info);
                        qDebug() << "Found match - PID:" << pid << "WindowID:" << winId << "Title:" << info.windowTitle;
                    }
                }
            }
        }
    }
    
    // 如果通过进程名没找到，尝试使用wmctrl搜索
    if (results.isEmpty()) {
        qDebug() << "No processes found, trying wmctrl search...";
        
        // 使用wmctrl查找窗口
        QProcess wmctrl;
        wmctrl.start("wmctrl", QStringList() << "-l");
        if (wmctrl.waitForFinished(3000)) {
            QString output = wmctrl.readAllStandardOutput();
            QStringList lines = output.split('\n', QString::SkipEmptyParts);
            
            qDebug() << "wmctrl found" << lines.size() << "windows";
            qDebug() << "wmctrl output:";
            for (const QString& line : lines) {
                qDebug() << "  " << line;
            }
            
            for (const QString& line : lines) {
                qDebug() << "Checking line:" << line << "for name:" << name;
                if (line.contains(name, Qt::CaseInsensitive)) {
                    qDebug() << "wmctrl found matching line:" << line;
                    
                    // 解析wmctrl输出: "0x0380010e  0 ubuntu rviz2"
                    QStringList parts = line.split(' ', QString::SkipEmptyParts);
                    if (parts.size() >= 4) {
                        QString windowIdHex = parts[0];
                        QString windowTitle = parts.mid(3).join(' '); // 合并标题部分
                        
                        // 转换十六进制窗口ID为十进制
                        bool ok;
                        WId windowId = windowIdHex.toULongLong(&ok, 16);
                        if (ok) {
                            qDebug() << "Found window by wmctrl - ID:" << windowId << "Title:" << windowTitle;
                            
                            // 尝试获取窗口的PID
                            qint64 windowPid = -1;
                            Display* display = XOpenDisplay(nullptr);
                            if (display) {
                                Window window = static_cast<Window>(windowId);
                                Atom pidAtom = XInternAtom(display, "_NET_WM_PID", False);
                                if (pidAtom != None) {
                                    Atom type;
                                    int format;
                                    unsigned long nItems, bytesAfter;
                                    unsigned char* propPid = nullptr;
                                    
                                    if (XGetWindowProperty(display, window, pidAtom, 0, 1, False, XA_CARDINAL,
                                                          &type, &format, &nItems, &bytesAfter, &propPid) == Success && propPid && nItems > 0) {
                                        windowPid = *reinterpret_cast<unsigned long*>(propPid);
                                    }
                                    if (propPid) XFree(propPid);
                                }
                                XCloseDisplay(display);
                            }
                            
                            ProcessWindowInfo info;
                            info.pid = windowPid > 0 ? windowPid : -1;
                            info.windowId = windowId;
                            info.processName = QString("PID: %1 | Name: %2").arg(windowPid).arg(name);
                            info.windowTitle = windowTitle;
                            
                            results.append(info);
                            qDebug() << "Added window from wmctrl - PID:" << windowPid << "WindowID:" << windowId << "Title:" << windowTitle;
                        }
                    }
                }
            }
        }
    }
    
    // 如果wmctrl也没找到，尝试直接搜索窗口标题
    if (results.isEmpty()) {
        qDebug() << "wmctrl search failed, trying direct window search...";
        Display* display = XOpenDisplay(nullptr);
        if (display) {
            Window root = DefaultRootWindow(display);
            Window* children;
            unsigned int nChildren;
            
            if (XQueryTree(display, root, &root, &root, &children, &nChildren)) {
                qDebug() << "Searching through" << nChildren << "windows...";
                
                for (unsigned int i = 0; i < nChildren; ++i) {
                    if (children[i] == None) continue;
                    
                    XWindowAttributes attrs;
                    if (XGetWindowAttributes(display, children[i], &attrs) == Success) {
                        // 获取窗口标题
                        char* windowName = nullptr;
                        QString title = "No Name";
                        if (XFetchName(display, children[i], &windowName) == Success && windowName) {
                            title = QString::fromUtf8(windowName);
                            XFree(windowName);
                        }
                        
                        // 如果窗口标题包含rviz，添加它
                        if (title.contains("rviz", Qt::CaseInsensitive) || title.contains("RViz", Qt::CaseInsensitive)) {
                            // 尝试获取窗口的PID
                            qint64 windowPid = -1;
                            Atom pidAtom = XInternAtom(display, "_NET_WM_PID", False);
                            if (pidAtom != None) {
                                Atom type;
                                int format;
                                unsigned long nItems, bytesAfter;
                                unsigned char* propPid = nullptr;
                                
                                if (XGetWindowProperty(display, children[i], pidAtom, 0, 1, False, XA_CARDINAL,
                                                      &type, &format, &nItems, &bytesAfter, &propPid) == Success && propPid && nItems > 0) {
                                    windowPid = *reinterpret_cast<unsigned long*>(propPid);
                                }
                                if (propPid) XFree(propPid);
                            }
                            
                            ProcessWindowInfo info;
                            info.pid = windowPid > 0 ? windowPid : -1;
                            info.windowId = children[i];
                            info.processName = QString("PID: %1 | Name: %2").arg(windowPid).arg(name);
                            info.windowTitle = title;
                            
                            results.append(info);
                            qDebug() << "Found by direct search - PID:" << windowPid << "WindowID:" << children[i] << "Title:" << title;
                        }
                    }
                }
            }
            XFree(children);
            XCloseDisplay(display);
        }
    }
#endif

#ifdef Q_OS_WIN
    // Windows实现
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 entry;
        entry.dwSize = sizeof(PROCESSENTRY32);
        
        if (Process32First(snapshot, &entry)) {
            do {
                QString processName = QString::fromWCharArray(entry.szExeFile);
                if (processName.contains(name, Qt::CaseInsensitive)) {
                    // 查找窗口
                    struct EnumData { qint64 pid; HWND hwnd; };
                    EnumData data = { entry.th32ProcessID, NULL };
                    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
                        EnumData* data = reinterpret_cast<EnumData*>(lParam);
                        DWORD windowPid;
                        GetWindowThreadProcessId(hwnd, &windowPid);
                        if (windowPid == static_cast<DWORD>(data->pid) && IsWindowVisible(hwnd)) {
                            data->hwnd = hwnd;
                            return FALSE;
                        }
                        return TRUE;
                    }, reinterpret_cast<LPARAM>(&data));
                    
                    if (data.hwnd) {
                        ProcessWindowInfo info;
                        info.pid = entry.th32ProcessID;
                        info.windowId = reinterpret_cast<WId>(data.hwnd);
                        info.processName = QString("PID: %1 | Name: %2").arg(entry.th32ProcessID).arg(processName);
                        
                        // 获取窗口标题
                        wchar_t windowTitle[256];
                        if (GetWindowTextW(data.hwnd, windowTitle, 256)) {
                            info.windowTitle = QString::fromWCharArray(windowTitle);
                        }
                        
                        results.append(info);
                    }
                }
            } while (Process32Next(snapshot, &entry));
        }
        CloseHandle(snapshot);
    }
#endif

    qDebug() << "Found" << results.size() << "matching processes and windows";
    return results;
}

void EmbeddedWidget::printProcessAndWindowInfo(const QString& name) {
    QList<ProcessWindowInfo> results = findProcessAndWindowByName(name);
    
    qDebug() << "=== Process and Window Search Results for '" << name << "' ===";
    qDebug() << "Found" << results.size() << "matches:";
    
    if (results.isEmpty()) {
        qDebug() << "No processes or windows found matching:" << name;
    } else {
        for (int i = 0; i < results.size(); ++i) {
            const ProcessWindowInfo& info = results[i];
            qDebug() << QString("Match %1:").arg(i + 1);
            qDebug() << "  PID:" << info.pid;
            qDebug() << "  Window ID (hex):" << QString::number(info.windowId, 16);
            qDebug() << "  Window ID (decimal):" << info.windowId;
            qDebug() << "  Process:" << info.processName;
            qDebug() << "  Window Title:" << info.windowTitle;
            qDebug() << "  Valid:" << (info.isValid() ? "Yes" : "No");
            qDebug() << "---";
        }
    }
    qDebug() << "===============================================";
}

void EmbeddedWidget::printAllWindows() {
    qDebug() << "=== All Windows Debug Info ===";
    
#ifdef Q_OS_LINUX
    Display* display = XOpenDisplay(nullptr);
    if (display) {
        Window root = DefaultRootWindow(display);
        Window* children;
        unsigned int nChildren;
        
        if (XQueryTree(display, root, &root, &root, &children, &nChildren)) {
            qDebug() << "Total windows found:" << nChildren;
            
            for (unsigned int i = 0; i < nChildren; ++i) {
                if (children[i] == None) continue;
                
                XWindowAttributes attrs;
                if (XGetWindowAttributes(display, children[i], &attrs) == Success) {
                    char* windowName = nullptr;
                    QString title = "No Name";
                    if (XFetchName(display, children[i], &windowName) == Success && windowName) {
                        title = QString::fromUtf8(windowName);
                        XFree(windowName);
                    }
                    
                    // 获取PID
                    Atom pidAtom = XInternAtom(display, "_NET_WM_PID", False);
                    qint64 pid = -1;
                    if (pidAtom != None) {
                        Atom type;
                        int format;
                        unsigned long nItems, bytesAfter;
                        unsigned char* propPid = nullptr;
                        
                        if (XGetWindowProperty(display, children[i], pidAtom, 0, 1, False, XA_CARDINAL,
                                              &type, &format, &nItems, &bytesAfter, &propPid) == Success && propPid && nItems > 0) {
                            pid = *reinterpret_cast<unsigned long*>(propPid);
                        }
                        if (propPid) XFree(propPid);
                    }
                    
                    qDebug() << QString("Window %1: ID=0x%2 PID=%3 Title='%4' MapState=%5")
                                .arg(i + 1)
                                .arg(children[i], 0, 16)
                                .arg(pid)
                                .arg(title)
                                .arg(attrs.map_state);
                }
            }
        }
        XFree(children);
        XCloseDisplay(display);
    }
#endif

    qDebug() << "=== End All Windows Debug Info ===";
}

void EmbeddedWidget::embedWindow(WId winId) {
    if (container) {
        layout()->removeWidget(container);
        container->deleteLater();
        container = nullptr;
    }

    if (winId == 0) {
        qDebug() << "Invalid window ID: 0";
        return;
    }

    // 简化的窗口验证 - 只做基本检查，避免过度干预
#ifdef Q_OS_LINUX
    Display* display = XOpenDisplay(nullptr);
    if (display) {
        Window window = static_cast<Window>(winId);
        XWindowAttributes attrs;
        
        if (XGetWindowAttributes(display, window, &attrs) == 0) {
            qDebug() << "Linux: Window does not exist or is invalid";
            XCloseDisplay(display);
            return;
        }
        
        qDebug() << "Linux: Window attributes - MapState:" << attrs.map_state 
                 << "Size:" << attrs.width << "x" << attrs.height;
        
        XCloseDisplay(display);
    }
#endif

    // 创建QWindow - 参考Python代码的简洁方式
    QWindow* foreignWindow = QWindow::fromWinId(winId);
    if (!foreignWindow) {
        qDebug() << "Failed to create QWindow from WinId:" << winId;
        return;
    }

    // 设置窗口标志 - 参考Python代码
    foreignWindow->setFlags(Qt::WindowType::FramelessWindowHint);

    // 创建容器 - 使用Qt的标准方式
    container = QWidget::createWindowContainer(foreignWindow, this);
    if (!container) {
        qDebug() << "Failed to create window container";
        return;
    }

    // 简化的属性配置 - 只设置必要的属性
    container->setAttribute(Qt::WA_NativeWindow, true);
    container->setFocusPolicy(Qt::StrongFocus);

    layout()->addWidget(container);

    // 设置合适的大小
    QSize targetSize = this->size();
    if (!targetSize.isValid() || targetSize.width() < 100 || targetSize.height() < 100) {
        targetSize = QSize(800, 600);
        this->resize(targetSize);
    }
    
    container->resize(targetSize);
    foreignWindow->resize(targetSize);

    // 确保窗口可见
    container->setVisible(true);
    foreignWindow->setVisible(true);

    qDebug() << "Successfully embedded window with WinId:" << winId;
    qDebug() << "Container size:" << container->size();
    qDebug() << "Foreign window size:" << foreignWindow->size();
    qDebug() << "Widget size:" << this->size();
}

WId EmbeddedWidget::findWindowByPid(qint64 pid) {
#ifdef Q_OS_WIN
    // Windows: Enumerate windows and match by PID
    struct EnumData { qint64 pid; HWND hwnd; };
    EnumData data = { pid, NULL };
    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
        EnumData* data = reinterpret_cast<EnumData*>(lParam);
        DWORD windowPid;
        GetWindowThreadProcessId(hwnd, &windowPid);
        if (windowPid == static_cast<DWORD>(data->pid) && IsWindowVisible(hwnd)) {
            data->hwnd = hwnd;
            return FALSE; // Found
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&data));
    return reinterpret_cast<WId>(data.hwnd);
#endif

#ifdef Q_OS_LINUX
    // Linux (X11): Traverse window tree and match _NET_WM_PID
    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        qDebug() << "Linux: Failed to open X11 display";
        return 0;
    }
    
    // 设置X11错误处理
    XSetErrorHandler(x11ErrorHandler);

    Window root = DefaultRootWindow(display);
    Window* children;
    unsigned int nChildren;
    
    // 检查根窗口是否有效
    if (root == None) {
        qDebug() << "Linux: Invalid root window";
        XCloseDisplay(display);
        return 0;
    }
    
    // 查询窗口树，添加错误检查
    int result = XQueryTree(display, root, &root, &root, &children, &nChildren);
    if (result == 0) {
        qDebug() << "Linux: XQueryTree failed";
        XCloseDisplay(display);
        return 0;
    }

    Atom pidAtom = XInternAtom(display, "_NET_WM_PID", False);
    if (pidAtom == None) {
        qDebug() << "Linux: Failed to intern _NET_WM_PID atom";
        XFree(children);
        XCloseDisplay(display);
        return 0;
    }
    
    // 首先尝试直接搜索顶级窗口
    for (unsigned int i = 0; i < nChildren; ++i) {
        // 检查窗口是否仍然存在
        if (children[i] == None) continue;
        
        Atom type;
        int format;
        unsigned long nItems, bytesAfter;
        unsigned char* propPid = nullptr;
        
        int propResult = XGetWindowProperty(display, children[i], pidAtom, 0, 1, False, XA_CARDINAL,
                                          &type, &format, &nItems, &bytesAfter, &propPid);
        
        if (propResult == Success && propPid && nItems > 0) {
            unsigned long windowPid = *reinterpret_cast<unsigned long*>(propPid);
            if (windowPid == static_cast<unsigned long>(pid)) {
                // 验证窗口是否可见
                XWindowAttributes attrs;
                if (XGetWindowAttributes(display, children[i], &attrs) == Success) {
                    qDebug() << "Linux: Found window for PID" << pid << "WinId:" << children[i] 
                             << "MapState:" << attrs.map_state << "Visible:" << (attrs.map_state == IsViewable);
                    
                    // 如果窗口未映射，尝试映射它
                    if (attrs.map_state != IsViewable) {
                        XMapWindow(display, children[i]);
                        XFlush(display);
                        // 重新检查
                        XGetWindowAttributes(display, children[i], &attrs);
                        qDebug() << "Linux: After mapping - MapState:" << attrs.map_state;
                    }
                    
                    if (attrs.map_state == IsViewable) {
                        WId winId = children[i];
                        XFree(propPid);
                        XFree(children);
                        XCloseDisplay(display);
                        qDebug() << "Linux: Successfully found visible window for PID" << pid << "WinId:" << winId;
                        return winId;
                    }
                }
            }
            if (propPid) XFree(propPid);
        }
    }
    
    // 如果直接搜索失败，尝试按窗口名称搜索
    qDebug() << "Linux: Direct search failed, trying name-based search for PID" << pid;
    
    // 最后尝试：搜索所有窗口，不限制PID匹配
    qDebug() << "Linux: Trying fallback search for any visible window";
    for (unsigned int i = 0; i < nChildren; ++i) {
        if (children[i] == None) continue;
        
        XWindowAttributes attrs;
        if (XGetWindowAttributes(display, children[i], &attrs) == Success) {
            // 放宽条件：不要求窗口必须是IsViewable状态
            qDebug() << "Linux: Checking window:" << children[i] << "MapState:" << attrs.map_state;
            
            // 获取窗口标题
            char* windowName = nullptr;
            QString title = "No Name";
            if (XFetchName(display, children[i], &windowName) == Success && windowName) {
                title = QString::fromUtf8(windowName);
                XFree(windowName);
            }
            qDebug() << "Linux: Window title:" << title;
            
            // 首先尝试通过PID属性匹配
            Atom pidAtom = XInternAtom(display, "_NET_WM_PID", False);
            qint64 windowPid = -1;
            if (pidAtom != None) {
                Atom type;
                int format;
                unsigned long nItems, bytesAfter;
                unsigned char* propPid = nullptr;
                
                if (XGetWindowProperty(display, children[i], pidAtom, 0, 1, False, XA_CARDINAL,
                                      &type, &format, &nItems, &bytesAfter, &propPid) == Success && propPid && nItems > 0) {
                    windowPid = *reinterpret_cast<unsigned long*>(propPid);
                    qDebug() << "Linux: Window PID:" << windowPid;
                }
                if (propPid) XFree(propPid);
            }
            
            // 检查PID匹配
            if (windowPid == static_cast<qint64>(pid)) {
                WId winId = children[i];
                XFree(children);
                XCloseDisplay(display);
                qDebug() << "Linux: Found window by PID match:" << winId << "PID:" << windowPid << "Title:" << title;
                return winId;
            }
            
            // 如果PID匹配失败，尝试通过窗口名称匹配
            if (title.contains("rviz", Qt::CaseInsensitive) || 
                title.contains("RViz", Qt::CaseInsensitive) ||
                title.contains("FreeCAD", Qt::CaseInsensitive) || 
                title.contains("freecad", Qt::CaseInsensitive)) {
                WId winId = children[i];
                XFree(children);
                XCloseDisplay(display);
                qDebug() << "Linux: Found target window by name:" << winId << "Name:" << title << "PID:" << windowPid;
                return winId;
            }
        }
    }
    XFree(children);
    XCloseDisplay(display);
    qDebug() << "Linux: No visible window found for PID" << pid;
    return 0;
#endif

    return 0; // Fallback for unsupported platforms
}

#ifdef Q_OS_LINUX
bool EmbeddedWidget::isValidX11Window(WId winId) {
    if (winId == 0) return false;
    
    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        qDebug() << "Linux: Failed to open X11 display for window validation";
        return false;
    }
    
    XSetErrorHandler(x11ErrorHandler);
    
    Window window = static_cast<Window>(winId);
    XWindowAttributes attrs;
    
    bool isValid = (XGetWindowAttributes(display, window, &attrs) == Success);
    
    if (isValid) {
        qDebug() << "Linux: Window validation successful - WinId:" << winId 
                 << "MapState:" << attrs.map_state << "Visible:" << (attrs.map_state == IsViewable);
    } else {
        qDebug() << "Linux: Window validation failed - WinId:" << winId;
    }
    
    XCloseDisplay(display);
    return isValid;
}


// 跨平台进程管理功能实现

QStringList EmbeddedWidget::listAllProcesses() {
    QStringList processes;

#ifdef Q_OS_WIN
    processes = getWindowsProcesses();
#elif defined(Q_OS_LINUX)
    processes = getUnixProcesses();
#endif

    return processes;
}

void EmbeddedWidget::printAllProcesses() {
    QStringList processes = listAllProcesses();

    qDebug() << "=== All Processes ===";
    qDebug() << "Total processes found:" << processes.size();
    qDebug() << "====================";

    for (const QString& process : processes) {
        qDebug() << process;
    }
    qDebug() << "====================";
}

// 进程搜索功能实现

QStringList EmbeddedWidget::searchProcessesByName(const QString& name) {
    QStringList allProcesses = listAllProcesses();
    QStringList matchedProcesses;

    for (const QString& process : allProcesses) {
        if (process.contains(name, Qt::CaseInsensitive)) {
            matchedProcesses.append(process);
        }
    }

    return matchedProcesses;
}

QStringList EmbeddedWidget::searchProcessesByKeyword(const QString& keyword) {
    QStringList allProcesses = listAllProcesses();
    QStringList matchedProcesses;

    QStringList keywords = keyword.split(' ', QString::SkipEmptyParts);

    for (const QString& process : allProcesses) {
        bool matches = true;
        for (const QString& kw : keywords) {
            if (!process.contains(kw, Qt::CaseInsensitive)) {
                matches = false;
                break;
            }
        }
        if (matches) {
            matchedProcesses.append(process);
        }
    }

    return matchedProcesses;
}

qint64 EmbeddedWidget::findPidByProcessName(const QString& processName) {
    QStringList processes = searchProcessesByName(processName);

    for (const QString& process : processes) {
        // 解析进程字符串获取PID
        QRegularExpression re("PID:\\s*(\\d+)");
        QRegularExpressionMatch match = re.match(process);
        if (match.hasMatch()) {
            bool ok;
            qint64 pid = match.captured(1).toLongLong(&ok);
            if (ok) {
                return pid;
            }
        }
    }

    return -1; // 未找到
}

QStringList EmbeddedWidget::getWindowsProcesses() {
    QStringList processes;

#ifdef Q_OS_WIN
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        qDebug() << "Failed to create process snapshot";
        return processes;
    }

    PROCESSENTRY32 entry;
    entry.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(snapshot, &entry)) {
        do {
            QString processName = QString::fromWCharArray(entry.szExeFile);
            QString processInfo = QString("PID: %1 | Name: %2 | Parent PID: %3")
                                      .arg(entry.th32ProcessID)
                                      .arg(processName)
                                      .arg(entry.th32ParentProcessID);
            processes.append(processInfo);
        } while (Process32Next(snapshot, &entry));
    }

    CloseHandle(snapshot);
#else
    qDebug() << "getWindowsProcesses() called on non-Windows platform";
#endif

    return processes;
}

QStringList EmbeddedWidget::getUnixProcesses() {
    QStringList processes;

#ifdef Q_OS_LINUX
    QProcess ps;
    ps.start("ps", QStringList() << "-e" << "-o" << "pid,ppid,comm,cmd");
    if (!ps.waitForFinished(5000)) {
        qDebug() << "Failed to execute ps command";
        return processes;
    }

    QString output = ps.readAllStandardOutput();
    QStringList lines = output.split('\n', QString::SkipEmptyParts);

    // Skip header line
    for (int i = 1; i < lines.size(); ++i) {
        QString line = lines[i].trimmed();
        if (!line.isEmpty()) {
            processes.append("PID: " + line);
        }
    }
#else
    qDebug() << "getUnixProcesses() called on non-Linux platform";
#endif

    return processes;
}

QString EmbeddedWidget::parseProcessLine(const QString& line, const QString& platform) {
    // 统一解析不同平台的进程输出行
    if (platform == "windows") {
        // Windows格式: PID: 1234 | Name: notepad.exe | Parent PID: 5678
        return line;
    } else if (platform == "unix" || platform == "macos") {
        // Unix/macOS格式: PID: 1234 5678 notepad /usr/bin/notepad
        return line;
    }

    return line;
}

// 窗口嵌入相关方法实现

void EmbeddedWidget::clearEmbeddedWindow() {
    if (container) {
        qDebug() << "Clearing embedded window";
        layout()->removeWidget(container);
        container->deleteLater();
        container = nullptr;
    }
}

void EmbeddedWidget::refreshEmbeddedWindow() {
    if (container) {
        qDebug() << "Refreshing embedded window";
        // 重新激活窗口以确保事件传递正常
        container->setFocus();
        container->activateWindow();

        // 强制重绘
        container->update();
        container->repaint();
    }
}

void EmbeddedWidget::forceRefreshEmbeddedWindow() {
    if (!container) return;
    
    QWindow* foreignWindow = container->windowHandle();
    if (!foreignWindow) return;
    
    qDebug() << "Force refreshing embedded window";
    
    // 简化的刷新逻辑 - 避免复杂的显示/隐藏操作
    container->update();
    container->repaint();
    foreignWindow->requestUpdate();
    
    // 确保窗口可见性
    container->setVisible(true);
    foreignWindow->setVisible(true);
    
    qDebug() << "Linux: Immediate refresh attempt";
    qDebug() << "Container visible:" << container->isVisible();
    qDebug() << "Foreign window visible:" << foreignWindow->isVisible();
    qDebug() << "Foreign window size:" << foreignWindow->size();
    
    // 简单的延迟刷新
    QTimer::singleShot(100, [this, foreignWindow]() {
        if (container && foreignWindow) {
            qDebug() << "Linux: Performing additional refresh for X11 window";
            container->update();
            container->repaint();
            foreignWindow->requestUpdate();
            
            qDebug() << "Linux: Final visibility check and refresh";
            qDebug() << "Container visible:" << container->isVisible();
            qDebug() << "Container size:" << container->size();
            qDebug() << "Parent size:" << this->size();
        }
    });
}

void EmbeddedWidget::detachEmbeddedWindow() {
    if (!container) {
        qDebug() << "No embedded window to detach";
        return;
    }

    qDebug() << "Detaching embedded window";

    QWindow* foreignWindow = container->windowHandle();
    if (!foreignWindow) {
        qDebug() << "Invalid foreign window handle";
        return;
    }

    // 保存窗口状态
    QSize currentSize = foreignWindow->size();
    QPoint currentPos = foreignWindow->position();
    bool wasVisible = foreignWindow->isVisible();
    
    qDebug() << "Window state before detach - Size:" << currentSize << "Pos:" << currentPos << "Visible:" << wasVisible;

    // 先进行Qt层分离，确保窗口独立
    // 重要：设置parent为nullptr是为了：
    // 1. 移除Qt窗口层次关系，让窗口重新成为顶级窗口
    // 2. 恢复窗口的独立性，不再受我们的容器控制
    // 3. 这与进程的父ID无关，进程关系由操作系统管理
    foreignWindow->setParent(nullptr);
    
    // 确保窗口可见和激活
    foreignWindow->setVisible(true);
    foreignWindow->raise();
    foreignWindow->requestActivate();
    
    // 恢复保存的大小和位置
    if (currentSize.isValid() && !currentSize.isEmpty()) {
        foreignWindow->resize(currentSize);
        qDebug() << "Restored size:" << currentSize;
    }
    
    if (currentPos.x() >= 0 && currentPos.y() >= 0) {
        foreignWindow->setPosition(currentPos);
        qDebug() << "Restored position:" << currentPos;
    }
    
    // 强制更新和重绘
    //foreignWindow->requestUpdate();
    
    // 平台特定的额外处理（更保守的方式）
#ifdef Q_OS_WIN
    WId winId = foreignWindow->winId();
    HWND hwnd = reinterpret_cast<HWND>(winId);
    if (hwnd && IsWindow(hwnd)) {
        // 显式解除原生父级关系，这是关键步骤，防止窗口"卡住"
        HWND oldParent = SetParent(hwnd, NULL);
        if (oldParent == NULL) {
            qDebug() << "Windows: Failed to set parent to NULL. Error:" << GetLastError();
        } else {
            qDebug() << "Windows: Successfully set parent to NULL from" << oldParent;
        }

        // 新增：恢复原始窗口风格，确保不是子窗口风格
        if (originalStyle != 0) {
            LONG newStyle = static_cast<LONG>(originalStyle | WS_VISIBLE);  // 强制添加可见标志
            newStyle &= ~WS_CHILD;  // 移除子窗口标志
            SetWindowLong(hwnd, GWL_STYLE, newStyle);
            qDebug() << "Windows: Restored style to:" << newStyle;
        }
        if (originalExStyle != 0) {
            SetWindowLong(hwnd, GWL_EXSTYLE, static_cast<LONG>(originalExStyle));
            qDebug() << "Windows: Restored exStyle to:" << originalExStyle;
        }

        // 强制设置窗口位置、置顶并添加 SWP_SHOWWINDOW 标志确保可见
        // 注意：如果位置/大小不需要改变，可调整 SWP_NOMOVE | SWP_NOSIZE
        BOOL success = SetWindowPos(hwnd, HWND_TOP, currentPos.x(), currentPos.y(), currentSize.width(), currentSize.height(),
                                    SWP_SHOWWINDOW | SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE);
        if (!success) {
            qDebug() << "Windows: SetWindowPos failed. Error:" << GetLastError();
        }

        // 确保窗口可见（从最小化恢复）
        ShowWindow(hwnd, SW_SHOW);
        ShowWindow(hwnd, SW_RESTORE);

        // 激活窗口
        SetForegroundWindow(hwnd);
        BringWindowToTop(hwnd);

        // 额外检查可见性
        if (IsWindowVisible(hwnd)) {
            qDebug() << "Windows: HWND is now visible" << hwnd;
        } else {
            qDebug() << "Windows: HWND still not visible after detach" << hwnd << ". Error:" << GetLastError();
        }
    } else {
        qDebug() << "Windows: Invalid HWND" << hwnd;
    }
#endif

#ifdef Q_OS_LINUX
    WId winId = foreignWindow->winId();
    Display* display = XOpenDisplay(nullptr);
    if (display) {
        // 设置X11错误处理
        XSetErrorHandler(x11ErrorHandler);
        Window window = static_cast<Window>(winId);
        
        // 检查窗口是否仍然存在
        XWindowAttributes attrs;
        if (XGetWindowAttributes(display, window, &attrs) == Success) {
            // 确保窗口映射和可见
            XMapWindow(display, window);
            XRaiseWindow(display, window);
            
            // 设置窗口属性，确保它是顶级窗口
            XSetWindowAttributes windowAttrs;
            windowAttrs.override_redirect = False;
            XChangeWindowAttributes(display, window, CWOverrideRedirect, &windowAttrs);
            
            // 确保窗口管理器知道这是一个顶级窗口
            Atom wmState = XInternAtom(display, "WM_STATE", False);
            if (wmState != None) {
                XDeleteProperty(display, window, wmState);
            }
            
            XFlush(display);
            qDebug() << "Linux: Ensured window visibility and restored to top-level" << winId;
        } else {
            qDebug() << "Linux: Window no longer exists" << winId;
        }
        XCloseDisplay(display);
    } else {
        qDebug() << "Linux: Failed to open X11 display for detach";
    }
#endif

    qDebug() << "Window detached successfully";

    // 清理容器
    layout()->removeWidget(container);
    container->deleteLater();
    container = nullptr;
}

bool EmbeddedWidget::detachWindow() {
    if (!container) {
        qDebug() << "No window to detach";
        return false;
    }

    try {
        detachEmbeddedWindow();
        return true;
    } catch (...) {
        qDebug() << "Failed to detach window";
        return false;
    }
}

void EmbeddedWidget::detachAndRestoreWindow() {
    if (!container) {
        qDebug() << "No embedded window to detach and restore";
        return;
    }

    qDebug() << "Detaching and restoring embedded window";
    
    // detachEmbeddedWindow() 已经处理了状态保存和恢复
    // 直接调用即可
    detachEmbeddedWindow();
    
    qDebug() << "Window detached and restored successfully";
}

// 重写事件处理方法以确保鼠标事件正确传递
void EmbeddedWidget::mousePressEvent(QMouseEvent *event) {
    if (container) {
        // 将鼠标事件传递给嵌入的窗口
        QMouseEvent* newEvent = new QMouseEvent(event->type(),
                                                container->mapFromParent(event->pos()),
                                                event->button(),
                                                event->buttons(),
                                                event->modifiers());
        QCoreApplication::postEvent(container, newEvent);
    }
    QWidget::mousePressEvent(event);
}

void EmbeddedWidget::mouseMoveEvent(QMouseEvent *event) {
    if (container) {
        // 将鼠标移动事件传递给嵌入的窗口
        QMouseEvent* newEvent = new QMouseEvent(event->type(),
                                                container->mapFromParent(event->pos()),
                                                event->button(),
                                                event->buttons(),
                                                event->modifiers());
        QCoreApplication::postEvent(container, newEvent);
    }
    QWidget::mouseMoveEvent(event);
}

void EmbeddedWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (container) {
        // 将鼠标释放事件传递给嵌入的窗口
        QMouseEvent* newEvent = new QMouseEvent(event->type(),
                                                container->mapFromParent(event->pos()),
                                                event->button(),
                                                event->buttons(),
                                                event->modifiers());
        QCoreApplication::postEvent(container, newEvent);
    }
    QWidget::mouseReleaseEvent(event);
}

void EmbeddedWidget::wheelEvent(QWheelEvent *event) {
    if (container) {
        // 将滚轮事件传递给嵌入的窗口
        QWheelEvent* newEvent = new QWheelEvent(container->mapFromParent(event->pos()),
                                                event->globalPos(),
                                                event->pixelDelta(),
                                                event->angleDelta(),
                                                event->buttons(),
                                                event->modifiers(),
                                                event->phase(),
                                                event->inverted());
        QCoreApplication::postEvent(container, newEvent);
    }
    QWidget::wheelEvent(event);
}

void EmbeddedWidget::contextMenuEvent(QContextMenuEvent *event) {
    if (!container) {
        QWidget::contextMenuEvent(event);
        return;
    }

    QMenu contextMenu(this);

    QAction* detachAction = contextMenu.addAction("Detach Window");
    QAction* detachRestoreAction = contextMenu.addAction("Detach & Restore Window");
    QAction* refreshAction = contextMenu.addAction("Refresh Window");
    QAction* clearAction = contextMenu.addAction("Clear Window");

    QAction* selectedAction = contextMenu.exec(event->globalPos());

    if (selectedAction == detachAction) {
        detachWindow();
    } else if (selectedAction == detachRestoreAction) {
        detachAndRestoreWindow();
    } else if (selectedAction == refreshAction) {
        refreshEmbeddedWindow();
    } else if (selectedAction == clearAction) {
        clearEmbeddedWindow();
    }

    QWidget::contextMenuEvent(event);
}

void EmbeddedWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    
    // 如果有嵌入的窗口，调整其大小以适应容器
    if (container) {
        QSize newSize = event->size();
        qDebug() << "Resizing embedded window to:" << newSize;
        
        container->resize(newSize);
        
        QWindow* foreignWindow = container->windowHandle();
        if (foreignWindow) {
            foreignWindow->resize(newSize);
            foreignWindow->requestUpdate();
        }
        
        container->update();
        container->repaint();
    }
}

#ifdef Q_OS_LINUX
void EmbeddedWidget::debugX11WindowInfo(WId winId) {
    Display* display = XOpenDisplay(nullptr);
    if (!display) return;
    
    Window window = static_cast<Window>(winId);
    
    // 基本属性
    XWindowAttributes attrs;
    if (XGetWindowAttributes(display, window, &attrs)) {
        qDebug() << "=== X11 Window Debug Info ===";
        qDebug() << "Window ID:" << window;
        qDebug() << "Map State:" << attrs.map_state;
        qDebug() << "Position:" << attrs.x << "," << attrs.y;
        qDebug() << "Size:" << attrs.width << "x" << attrs.height;
        qDebug() << "Depth:" << attrs.depth;
        qDebug() << "Class:" << (attrs.c_class == InputOutput ? "InputOutput" : "InputOnly");
    }
    
    // 窗口名称
    char* name = nullptr;
    if (XFetchName(display, window, &name)) {
        qDebug() << "Window Name:" << (name ? name : "NULL");
        XFree(name);
    }
    
    // PID属性
    Atom pidAtom = XInternAtom(display, "_NET_WM_PID", False);
    Atom type;
    int format;
    unsigned long nItems, bytesAfter;
    unsigned char* pidData = nullptr;
    
    if (XGetWindowProperty(display, window, pidAtom, 0, 1, False, 
                          XA_CARDINAL, &type, &format, &nItems, 
                          &bytesAfter, &pidData) == Success && pidData) {
        qDebug() << "PID:" << *reinterpret_cast<unsigned long*>(pidData);
        XFree(pidData);
    }
    
    XCloseDisplay(display);
    qDebug() << "=============================";
}
#endif
