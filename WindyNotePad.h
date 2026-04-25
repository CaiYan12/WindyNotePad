#ifndef WINDYNOTEPAD_H
#define WINDYNOTEPAD_H

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QToolBar>
#include <QDockWidget>
#include <QListWidget>
#include <QLabel>
#include <QSettings>
#include <QTimer>
#include <QStatusBar>

class WindyNotePad : public QMainWindow
{
    Q_OBJECT

public:
    WindyNotePad(QWidget *parent = nullptr);
    ~WindyNotePad();

private slots:
    void openFile();           // 打开文件
    void saveFile();           // 保存文件
    void onRecentFileClicked(QListWidgetItem* item); // 打开最近文件
    void updateStatusBar();    // 更新状态栏
    void updateClock();        // 更新时间

private:
    void setupUI();            // 初始化UI
    void applyDarkStyle();     // 应用暗色主题
    void loadRecentFiles();    // 加载最近文件列表
    void saveRecentFiles();    // 保存最近文件列表
    void addToRecent(const QString &path); // 添加到最近列表
    void removeFromRecent(const QString &path); // 从最近列表移除
    bool maybeSave();          // 文件修改时提示保存，返回是否可继续
    void closeCurrentFile();   // 关闭当前文件
    void closeEvent(QCloseEvent *event) override; // 窗口关闭事件

    // 核心控件
    QPlainTextEdit *m_textEdit;
    QToolBar *m_toolBar;
    QDockWidget *m_dock;
    QListWidget *m_recentList;
    
    // 状态栏标签
    QLabel *m_labelFile;
    QLabel *m_labelChars;
    QLabel *m_labelEncoding;
    QLabel *m_labelTime;

    QSettings *m_settings;     // 配置存储
    QString m_currentFile;      // 当前文件路径
    QStringList m_recentFiles;  // 最近文件列表
    bool m_modified = false;    // 当前文件是否已修改
    static const int MAX_RECENT = 10;
};

#endif // WINDYNOTEPAD_H