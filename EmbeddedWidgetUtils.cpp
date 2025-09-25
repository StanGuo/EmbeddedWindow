#include "EmbeddedWidgetUtils.h"
#include "EmbeddedWidget.h"

EmbeddedWidgetUtils::EmbeddedWidgetUtils(QWidget *parent)
    : QWidget(parent)
    , m_embedWidget(nullptr)
    , m_pidLineEdit(nullptr)
    , m_windowIdLineEdit(nullptr)
    , m_searchLineEdit(nullptr)
    , m_processTextEdit(nullptr)
    , m_embedButton(nullptr)
    , m_embedWindowIdButton(nullptr)
    , m_searchButton(nullptr)
    , m_searchAndEmbedButton(nullptr)
    , m_listProcessesButton(nullptr)
    , m_printProcessesButton(nullptr)
    , m_clearEmbedButton(nullptr)
    , m_refreshEmbedButton(nullptr)
    , m_detachButton(nullptr)
    , m_detachRestoreButton(nullptr)
    , m_separator1(nullptr)
    , m_separator2(nullptr)
    , m_separator3(nullptr)
    , m_separator4(nullptr)
{
    setupUI();
}

EmbeddedWidgetUtils::~EmbeddedWidgetUtils()
{
    // Qt的父子关系会自动清理子控件
}

void EmbeddedWidgetUtils::bindEmbeddedWidget(EmbeddedWidget* widget)
{
    m_embedWidget = widget;
    if (m_embedWidget) {
        // 可以在这里添加额外的绑定逻辑
        qDebug() << "EmbeddedWidget bound successfully";
    }
}

void EmbeddedWidgetUtils::setupUI()
{
    createWidgets();
    setupLayout();
    setupConnections();
}

void EmbeddedWidgetUtils::createWidgets()
{
    // PID输入和嵌入按钮
    m_pidLineEdit = new QLineEdit();
    m_pidLineEdit->setPlaceholderText("Enter PID to embed...");
    m_embedButton = new QPushButton("Embed Window");
    
    // 窗口ID输入和嵌入按钮
    m_windowIdLineEdit = new QLineEdit();
    m_windowIdLineEdit->setPlaceholderText("Enter Window ID (e.g., 0x0380010e)...");
    m_embedWindowIdButton = new QPushButton("Embed by Window ID");
    
    // 进程搜索功能
    m_searchLineEdit = new QLineEdit();
    m_searchLineEdit->setPlaceholderText("Search processes by name...");
    m_searchButton = new QPushButton("Search Processes");
    m_searchAndEmbedButton = new QPushButton("Search & Embed First Match");
    m_nameSearchButton = new QPushButton("Search by Name (PID + Window ID)");
    
    // 进程管理按钮
    m_listProcessesButton = new QPushButton("List All Processes");
    m_debugWindowsButton = new QPushButton("Debug All Windows");
    m_printProcessesButton = new QPushButton("Print Processes to Console");
    
    // 窗口嵌入控制按钮
    m_clearEmbedButton = new QPushButton("Clear Embedded Window");
    m_refreshEmbedButton = new QPushButton("Refresh Embedded Window");
    m_forceRefreshButton = new QPushButton("Force Refresh Window");
    m_detachButton = new QPushButton("Detach Window");
    m_detachRestoreButton = new QPushButton("Detach & Restore Window");
    
    // 分隔线标签
    m_separator1 = new QLabel("--- PID Embed ---");
    m_separator2 = new QLabel("--- Search ---");
    m_separator3 = new QLabel("--- Process List ---");
    m_separator4 = new QLabel("--- Window Control ---");
    
    // 进程列表显示
    m_processTextEdit = new QTextEdit();
    m_processTextEdit->setReadOnly(true);
}

void EmbeddedWidgetUtils::setupLayout()
{
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    
    // 左侧控制面板
    QGroupBox* controlGroup = new QGroupBox("Process Control");
    QVBoxLayout* controlLayout = new QVBoxLayout();
    
    controlLayout->addWidget(m_separator1);
    controlLayout->addWidget(m_pidLineEdit);
    controlLayout->addWidget(m_embedButton);
    controlLayout->addWidget(m_windowIdLineEdit);
    controlLayout->addWidget(m_embedWindowIdButton);
    
    controlLayout->addWidget(m_separator2);
    controlLayout->addWidget(m_searchLineEdit);
    controlLayout->addWidget(m_searchButton);
    controlLayout->addWidget(m_searchAndEmbedButton);
    controlLayout->addWidget(m_nameSearchButton);
    
    controlLayout->addWidget(m_separator3);
    controlLayout->addWidget(m_listProcessesButton);
    controlLayout->addWidget(m_debugWindowsButton);
    controlLayout->addWidget(m_printProcessesButton);
    
    controlLayout->addWidget(m_separator4);
    controlLayout->addWidget(m_clearEmbedButton);
    controlLayout->addWidget(m_refreshEmbedButton);
    controlLayout->addWidget(m_forceRefreshButton);
    controlLayout->addWidget(m_detachButton);
    controlLayout->addWidget(m_detachRestoreButton);
    
    controlGroup->setLayout(controlLayout);
    
    // 右侧进程列表显示
    QGroupBox* processGroup = new QGroupBox("Process List");
    QVBoxLayout* processLayout = new QVBoxLayout();
    processLayout->addWidget(m_processTextEdit);
    processGroup->setLayout(processLayout);
    
    // 添加到主布局
    mainLayout->addWidget(controlGroup, 1);
    mainLayout->addWidget(processGroup, 1);
}

void EmbeddedWidgetUtils::setupConnections()
{
    // 连接信号和槽
    connect(m_embedButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onEmbedButtonClicked);
    connect(m_embedWindowIdButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onEmbedWindowIdButtonClicked);
    connect(m_searchButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onSearchButtonClicked);
    connect(m_searchAndEmbedButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onSearchAndEmbedButtonClicked);
    connect(m_nameSearchButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onNameSearchButtonClicked);
    connect(m_listProcessesButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onListProcessesButtonClicked);
    connect(m_debugWindowsButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onDebugWindowsButtonClicked);
    connect(m_printProcessesButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onPrintProcessesButtonClicked);
    connect(m_clearEmbedButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onClearEmbedButtonClicked);
    connect(m_refreshEmbedButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onRefreshEmbedButtonClicked);
    connect(m_forceRefreshButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onForceRefreshButtonClicked);
    connect(m_detachButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onDetachButtonClicked);
    connect(m_detachRestoreButton, &QPushButton::clicked, this, &EmbeddedWidgetUtils::onDetachRestoreButtonClicked);
    connect(m_searchLineEdit, &QLineEdit::returnPressed, this, &EmbeddedWidgetUtils::onSearchLineEditReturnPressed);
}

void EmbeddedWidgetUtils::connectSignals()
{
    // 这个方法可以在绑定EmbeddedWidget后调用，用于额外的信号连接
    if (m_embedWidget) {
        // 可以在这里连接EmbeddedWidget的信号到Utils的信号
        // 例如：connect(m_embedWidget, &EmbeddedWidget::someSignal, this, &EmbeddedWidgetUtils::someSlot);
    }
}

void EmbeddedWidgetUtils::updateProcessList()
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    QStringList processes = m_embedWidget->listAllProcesses();
    m_processTextEdit->clear();
    m_processTextEdit->append(QString("Found %1 processes:\n").arg(processes.size()));
    for (const QString& process : processes) {
        m_processTextEdit->append(process);
    }
}

void EmbeddedWidgetUtils::clearProcessList()
{
    m_processTextEdit->clear();
}

void EmbeddedWidgetUtils::performSearch(const QString& searchText)
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    QStringList results = m_embedWidget->searchProcessesByName(searchText);
    m_processTextEdit->clear();
    m_processTextEdit->append(QString("Search results for '%1' (%2 matches):\n").arg(searchText).arg(results.size()));
    
    if (results.isEmpty()) {
        m_processTextEdit->append("No processes found matching your search.");
    } else {
        for (const QString& process : results) {
            m_processTextEdit->append(process);
        }
    }
    
    emit searchCompleted(results);
}

void EmbeddedWidgetUtils::performSearchAndEmbed(const QString& searchText)
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    qint64 pid = m_embedWidget->findPidByProcessName(searchText);
    if (pid > 0) {
        m_embedWidget->embedByPid(pid);
        QMessageBox::information(this, "Embed Success", 
            QString("Successfully embedded process '%1' with PID %2").arg(searchText).arg(pid));
        emit windowEmbedded(pid);
    } else {
        QMessageBox::warning(this, "Embed Failed", 
            QString("No process found with name containing '%1'").arg(searchText));
    }
}

void EmbeddedWidgetUtils::performNameSearch(const QString& searchText)
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    if (searchText.trimmed().isEmpty()) {
        QMessageBox::warning(this, "Search Error", "Please enter a search term.");
        return;
    }
    
    // 在控制台打印详细信息
    m_embedWidget->printProcessAndWindowInfo(searchText);
    
    // 在UI中显示结果
    QList<EmbeddedWidget::ProcessWindowInfo> results = m_embedWidget->findProcessAndWindowByName(searchText);
    
    m_processTextEdit->clear();
    m_processTextEdit->append(QString("=== Search Results for '%1' ===").arg(searchText));
    m_processTextEdit->append(QString("Found %1 matches:\n").arg(results.size()));
    
    if (results.isEmpty()) {
        m_processTextEdit->append("No processes or windows found matching your search.");
    } else {
        for (int i = 0; i < results.size(); ++i) {
            const EmbeddedWidget::ProcessWindowInfo& info = results[i];
            m_processTextEdit->append(QString("Match %1:").arg(i + 1));
            m_processTextEdit->append(QString("  PID: %1").arg(info.pid));
            m_processTextEdit->append(QString("  Window ID (hex): 0x%1").arg(info.windowId, 0, 16));
            m_processTextEdit->append(QString("  Window ID (decimal): %1").arg(info.windowId));
            m_processTextEdit->append(QString("  Process: %1").arg(info.processName));
            m_processTextEdit->append(QString("  Window Title: %1").arg(info.windowTitle));
            m_processTextEdit->append(QString("  Valid: %1").arg(info.isValid() ? "Yes" : "No"));
            m_processTextEdit->append("---");
        }
    }
    
    emit searchCompleted(QStringList()); // 触发搜索完成信号
}

void EmbeddedWidgetUtils::embedByPid(qint64 pid)
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    if (pid > 0) {
        m_embedWidget->embedByPid(pid);
        emit windowEmbedded(pid);
    } else {
        QMessageBox::warning(this, "Invalid PID", "Please enter a valid PID number.");
    }
}

void EmbeddedWidgetUtils::embedByWindowId(WId windowId)
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    if (windowId > 0) {
        m_embedWidget->embedByWindowId(windowId);
        emit windowEmbedded(static_cast<qint64>(windowId));
    } else {
        QMessageBox::warning(this, "Invalid Window ID", "Please enter a valid Window ID.");
    }
}

void EmbeddedWidgetUtils::clearEmbeddedWindow()
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    m_embedWidget->clearEmbeddedWindow();
    QMessageBox::information(this, "Clear Window", "Embedded window has been cleared.");
    emit windowDetached();
}

void EmbeddedWidgetUtils::refreshEmbeddedWindow()
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    m_embedWidget->refreshEmbeddedWindow();
    QMessageBox::information(this, "Refresh Window", "Embedded window has been refreshed.");
}

void EmbeddedWidgetUtils::onForceRefreshButtonClicked()
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    if (!m_embedWidget->isWindowEmbedded()) {
        QMessageBox::warning(this, "Error", "No window is currently embedded.");
        return;
    }
    
    m_embedWidget->forceRefreshEmbeddedWindow();
    QMessageBox::information(this, "Force Refresh", "Force refresh has been applied to the embedded window.");
}

void EmbeddedWidgetUtils::detachWindow()
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    if (m_embedWidget->isWindowEmbedded()) {
        bool success = m_embedWidget->detachWindow();
        if (success) {
            QMessageBox::information(this, "Detach Window", "Window has been detached successfully.");
            emit windowDetached();
        } else {
            QMessageBox::warning(this, "Detach Failed", "Failed to detach window.");
        }
    } else {
        QMessageBox::warning(this, "No Window", "No window is currently embedded.");
    }
}

void EmbeddedWidgetUtils::detachAndRestoreWindow()
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    if (m_embedWidget->isWindowEmbedded()) {
        m_embedWidget->detachAndRestoreWindow();
        QMessageBox::information(this, "Detach & Restore", "Window has been detached and restored to its original state.");
        emit windowDetached();
    } else {
        QMessageBox::warning(this, "No Window", "No window is currently embedded.");
    }
}

// 槽函数实现
void EmbeddedWidgetUtils::onEmbedButtonClicked()
{
    bool ok;
    qint64 pid = m_pidLineEdit->text().toLongLong(&ok);
    if (ok && pid > 0) {
        qDebug() << "Attempting to embed window for PID:" << pid;
        embedByPid(pid);
    } else {
        QMessageBox::warning(this, "Invalid PID", "Please enter a valid PID number.");
    }
}

void EmbeddedWidgetUtils::onEmbedWindowIdButtonClicked()
{
    QString text = m_windowIdLineEdit->text().trimmed();
    if (text.isEmpty()) {
        QMessageBox::warning(this, "Invalid Window ID", "Please enter a Window ID.");
        return;
    }
    
    // 支持十六进制格式 (0x开头) 和十进制格式
    bool ok;
    WId windowId;
    
    if (text.startsWith("0x", Qt::CaseInsensitive)) {
        // 十六进制格式
        windowId = text.toULongLong(&ok, 16);
        qDebug() << "Converting hex window ID:" << text << "->" << windowId;
    } else {
        // 十进制格式
        windowId = text.toULongLong(&ok, 10);
        qDebug() << "Converting decimal window ID:" << text << "->" << windowId;
    }
    
    if (ok && windowId > 0) {
        qDebug() << "Attempting to embed window with ID:" << windowId;
        qDebug() << "Window ID in hex:" << QString::number(windowId, 16);
        qDebug() << "Window ID in decimal:" << windowId;
        embedByWindowId(windowId);
    } else {
        QMessageBox::warning(this, "Invalid Window ID", 
            "Please enter a valid Window ID (e.g., 0x0380010e or 58720270).");
    }
}

void EmbeddedWidgetUtils::onSearchButtonClicked()
{
    QString searchText = m_searchLineEdit->text().trimmed();
    if (searchText.isEmpty()) {
        QMessageBox::warning(this, "Search Error", "Please enter a search term.");
        return;
    }
    performSearch(searchText);
}

void EmbeddedWidgetUtils::onSearchAndEmbedButtonClicked()
{
    QString searchText = m_searchLineEdit->text().trimmed();
    if (searchText.isEmpty()) {
        QMessageBox::warning(this, "Search Error", "Please enter a search term.");
        return;
    }
    performSearchAndEmbed(searchText);
}

void EmbeddedWidgetUtils::onNameSearchButtonClicked()
{
    QString searchText = m_searchLineEdit->text().trimmed();
    if (searchText.isEmpty()) {
        QMessageBox::warning(this, "Search Error", "Please enter a search term.");
        return;
    }
    performNameSearch(searchText);
}

void EmbeddedWidgetUtils::onListProcessesButtonClicked()
{
    updateProcessList();
    
    // 同时显示窗口列表
    if (m_embedWidget) {
        QProcess wmctrl;
        wmctrl.start("wmctrl", QStringList() << "-l");
        if (wmctrl.waitForFinished(3000)) {
            QString output = wmctrl.readAllStandardOutput();
            m_processTextEdit->append("\n=== 当前窗口列表 ===");
            m_processTextEdit->append(output);
        }
    }
}

void EmbeddedWidgetUtils::onDebugWindowsButtonClicked()
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    m_embedWidget->printAllWindows();
    QMessageBox::information(this, "Debug Windows", "All windows information has been printed to the console.");
}

void EmbeddedWidgetUtils::onPrintProcessesButtonClicked()
{
    if (!m_embedWidget) {
        QMessageBox::warning(this, "Error", "No EmbeddedWidget bound.");
        return;
    }
    
    m_embedWidget->printAllProcesses();
    QMessageBox::information(this, "Process List", "Process list has been printed to the console.");
}

void EmbeddedWidgetUtils::onClearEmbedButtonClicked()
{
    clearEmbeddedWindow();
}

void EmbeddedWidgetUtils::onRefreshEmbedButtonClicked()
{
    refreshEmbeddedWindow();
}

void EmbeddedWidgetUtils::onDetachButtonClicked()
{
    detachWindow();
}

void EmbeddedWidgetUtils::onDetachRestoreButtonClicked()
{
    detachAndRestoreWindow();
}

void EmbeddedWidgetUtils::onSearchLineEditReturnPressed()
{
    onSearchButtonClicked();
}