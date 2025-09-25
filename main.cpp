#include <QApplication>
#include <QMainWindow>
#include <QPalette>
#include <QColor>
#include <QStyleFactory>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDebug>
#include "EmbeddedWidget.h"
#include "EmbeddedWidgetUtils.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow mainWindow;
    mainWindow.setWindowTitle("Process Manager & Window Embedder");
    mainWindow.resize(1000, 700);

    // 创建EmbeddedWidget和Utils
    EmbeddedWidget* embedWidget = new EmbeddedWidget();
    EmbeddedWidgetUtils* utils = new EmbeddedWidgetUtils();
    
    // 绑定EmbeddedWidget到Utils
    utils->bindEmbeddedWidget(embedWidget);
    
    // 创建主布局
    QHBoxLayout* mainLayout = new QHBoxLayout();
    
    // 添加Utils控件（包含所有控制面板和进程列表）
    mainLayout->addWidget(utils, 2);
    
    // 添加嵌入窗口区域
    QGroupBox* embedGroup = new QGroupBox("Embedded Window");
    QVBoxLayout* embedLayout = new QVBoxLayout();
    embedLayout->addWidget(embedWidget);
    embedGroup->setLayout(embedLayout);
    
    mainLayout->addWidget(embedGroup, 3);
    
    QWidget* centralWidget = new QWidget();
    centralWidget->setLayout(mainLayout);
    mainWindow.setCentralWidget(centralWidget);
    
    // 连接Utils的信号到主窗口（可选）
    QObject::connect(utils, &EmbeddedWidgetUtils::windowEmbedded, 
                     [&mainWindow](qint64 pid) {
                         qDebug() << "Window embedded with PID:" << pid;
                     });
    
    QObject::connect(utils, &EmbeddedWidgetUtils::windowDetached, 
                     [&mainWindow]() {
                         qDebug() << "Window detached";
                     });
    
    QObject::connect(utils, &EmbeddedWidgetUtils::searchCompleted, 
                     [&mainWindow](const QStringList& results) {
                         qDebug() << "Search completed, found" << results.size() << "results";
                     });
    
    mainWindow.show();
    
    return app.exec();
}

#ifdef Q_OS_WIN
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    Q_UNUSED(hInstance)
    Q_UNUSED(hPrevInstance)
    Q_UNUSED(lpCmdLine)
    Q_UNUSED(nCmdShow)
    
    int argc = 0;
    char **argv = nullptr;
    return main(argc, argv);
}
#endif