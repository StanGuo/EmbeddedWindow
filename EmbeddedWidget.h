#ifndef EMBEDDEDWIDGET_H
#define EMBEDDEDWIDGET_H

#include <QWidget>
#include <QDebug>
#include <QStringList>
#include <QProcess>
#include <QMap>
#include <QMouseEvent>

class QVBoxLayout;
class QTimer;
class QWindow;
class QMainWindow;

class EmbeddedWidget : public QWidget {
    Q_OBJECT

public:
    EmbeddedWidget(QWidget *parent = nullptr);
    ~EmbeddedWidget() override;

    void embedByPid(qint64 pid);
    void embedByWindowId(WId windowId);  // 新增：直接通过窗口ID嵌入
    qint64 findPidByName(const QString& processName);
    
    QStringList listAllProcesses();
    void printAllProcesses();
    
    QStringList searchProcessesByName(const QString& name);
    QStringList searchProcessesByKeyword(const QString& keyword);
    qint64 findPidByProcessName(const QString& processName);
    
    struct ProcessWindowInfo {
        qint64 pid;
        WId windowId;
        QString processName;
        QString windowTitle;
        bool isValid() const { return pid > 0 && windowId != 0; }
    };
    QList<ProcessWindowInfo> findProcessAndWindowByName(const QString& name);
    void printProcessAndWindowInfo(const QString& name);
    void printAllWindows(); 
    
    void clearEmbeddedWindow();
    bool isWindowEmbedded() const { return container != nullptr; }
    void refreshEmbeddedWindow();
    void forceRefreshEmbeddedWindow();
    
    void detachEmbeddedWindow();
    bool detachWindow();
    void detachAndRestoreWindow();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QWidget* container;
    
    long long originalStyle;    // 保存原始 GWL_STYLE
    long long originalExStyle;  // 保存原始 GWL_EXSTYLE

    void embedWindow(WId winId);
    WId findWindowByPid(qint64 pid);
    
#ifdef Q_OS_LINUX
    bool isValidX11Window(WId winId);
    void debugX11WindowInfo(WId winId);
#endif
    
    QStringList getWindowsProcesses();
    QStringList getUnixProcesses();
    
    QString parseProcessLine(const QString& line, const QString& platform);
};

#endif // EMBEDDEDWIDGET_H
