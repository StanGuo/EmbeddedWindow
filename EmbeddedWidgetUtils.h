#ifndef EMBEDDEDWIDGETUTILS_H
#define EMBEDDEDWIDGETUTILS_H

#include <QWidget>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>

class EmbeddedWidget;

class EmbeddedWidgetUtils : public QWidget
{
    Q_OBJECT

public:
    explicit EmbeddedWidgetUtils(QWidget *parent = nullptr);
    ~EmbeddedWidgetUtils() override;

    // 绑定EmbeddedWidget
    void bindEmbeddedWidget(EmbeddedWidget* widget);
    EmbeddedWidget* getEmbeddedWidget() const { return m_embedWidget; }

    // 界面控制方法
    void setupUI();
    void connectSignals();
    void updateProcessList();
    void clearProcessList();

    // 搜索功能
    void performSearch(const QString& searchText);
    void performSearchAndEmbed(const QString& searchText);
    void performNameSearch(const QString& searchText);

    // 窗口控制
    void embedByPid(qint64 pid);
    void embedByWindowId(WId windowId);
    void clearEmbeddedWindow();
    void refreshEmbeddedWindow();
    void detachWindow();
    void detachAndRestoreWindow();

signals:
    void windowEmbedded(qint64 pid);
    void windowDetached();
    void searchCompleted(const QStringList& results);

private slots:
    void onEmbedButtonClicked();
    void onEmbedWindowIdButtonClicked();
    void onSearchButtonClicked();
    void onSearchAndEmbedButtonClicked();
    void onNameSearchButtonClicked();
    void onListProcessesButtonClicked();
    void onDebugWindowsButtonClicked();
    void onPrintProcessesButtonClicked();
    void onClearEmbedButtonClicked();
    void onRefreshEmbedButtonClicked();
    void onForceRefreshButtonClicked();
    void onDetachButtonClicked();
    void onDetachRestoreButtonClicked();
    void onSearchLineEditReturnPressed();

private:
    void createWidgets();
    void setupLayout();
    void setupConnections();

private:
    EmbeddedWidget* m_embedWidget;

    // UI控件
    QLineEdit* m_pidLineEdit;
    QLineEdit* m_windowIdLineEdit;  // 新增：窗口ID输入框
    QLineEdit* m_searchLineEdit;
    QTextEdit* m_processTextEdit;
    
    // 按钮
    QPushButton* m_embedButton;
    QPushButton* m_embedWindowIdButton;  // 新增：窗口ID嵌入按钮
    QPushButton* m_searchButton;
    QPushButton* m_searchAndEmbedButton;
    QPushButton* m_nameSearchButton;
    QPushButton* m_listProcessesButton;
    QPushButton* m_debugWindowsButton;
    QPushButton* m_printProcessesButton;
    QPushButton* m_clearEmbedButton;
    QPushButton* m_refreshEmbedButton;
    QPushButton* m_forceRefreshButton;
    QPushButton* m_detachButton;
    QPushButton* m_detachRestoreButton;
    
    // 标签
    QLabel* m_separator1;
    QLabel* m_separator2;
    QLabel* m_separator3;
    QLabel* m_separator4;
};

#endif // EMBEDDEDWIDGETUTILS_H