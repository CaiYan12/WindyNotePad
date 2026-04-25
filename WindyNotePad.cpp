#include "WindyNotePad.h"
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QDateTime>
#include <QCloseEvent>
#include <QApplication> // <--- 确保包含这个
#include <QHBoxLayout>
#include <QVBoxLayout>

WindyNotePad::WindyNotePad(QWidget *parent)
    : QMainWindow(parent), m_settings(new QSettings("WindySoft", "WindyNotePad", this))
{
    setupUI();
    applyDarkStyle();
    loadRecentFiles();
    
    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &WindyNotePad::updateClock);
    timer->start(1000);
    updateClock();
}

WindyNotePad::~WindyNotePad() {}

void WindyNotePad::setupUI()
{
    m_textEdit = new QPlainTextEdit(this);
    setCentralWidget(m_textEdit);
    connect(m_textEdit, &QPlainTextEdit::textChanged, this, &WindyNotePad::updateStatusBar);
    connect(m_textEdit, &QPlainTextEdit::modificationChanged, this, [this](bool changed) {
        m_modified = changed;
        QString title = m_currentFile.isEmpty() ? QString("未命名") : QFileInfo(m_currentFile).fileName();
        if (m_modified) title += " *";
        setWindowTitle(title + " - Windy NotePad");
    });

    m_toolBar = addToolBar("Main Toolbar");
    m_toolBar->setMovable(false);
    QAction *actOpen = m_toolBar->addAction("打开 (Ctrl+O)");
    actOpen->setShortcut(QKeySequence::Open);
    QAction *actSave = m_toolBar->addAction("保存 (Ctrl+S)");
    actSave->setShortcut(QKeySequence::Save);
    QAction *actClose = m_toolBar->addAction("关闭 (Esc)");
    actClose->setShortcut(Qt::Key_Escape);
    connect(actOpen, &QAction::triggered, this, &WindyNotePad::openFile);
    connect(actSave, &QAction::triggered, this, &WindyNotePad::saveFile);
    connect(actClose, &QAction::triggered, this, &WindyNotePad::closeCurrentFile);

    m_dock = new QDockWidget("最近文件", this);
    QWidget *dockContainer = new QWidget();
    QVBoxLayout *dockLayout = new QVBoxLayout(dockContainer);
    dockLayout->setContentsMargins(0, 0, 0, 0);
    dockLayout->setSpacing(0);

    m_recentList = new QListWidget();
    QPushButton *btnClearAll = new QPushButton("清除所有记录");
    btnClearAll->setStyleSheet(
        "QPushButton { color:#999; border:none; border-top:1px solid #3c3c3c; "
        "padding:6px; background:transparent; }"
        "QPushButton:hover { color:#ff6666; background:#2a1a1a; }");
    btnClearAll->setCursor(Qt::PointingHandCursor);

    dockLayout->addWidget(m_recentList, 1);
    dockLayout->addWidget(btnClearAll);
    m_dock->setWidget(dockContainer);
    m_dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetClosable);
    addDockWidget(Qt::LeftDockWidgetArea, m_dock);

    connect(btnClearAll, &QPushButton::clicked, this, [this]() {
        if (m_recentFiles.isEmpty()) return;
        if (m_recentFiles.contains(m_currentFile)) {
            if (!maybeSave()) return;
            m_textEdit->clear();
            m_currentFile.clear();
            m_labelFile->setText("未命名");
            m_textEdit->document()->setModified(false);
            m_modified = false;
            setWindowTitle("Windy NotePad");
        }
        m_recentFiles.clear();
        saveRecentFiles();
        QTimer::singleShot(0, this, [this]() { loadRecentFiles(); });
    });

    m_labelFile = new QLabel("未命名");
    m_labelChars = new QLabel("字符数: 0");
    m_labelEncoding = new QLabel("UTF-8");
    m_labelTime = new QLabel();

    // 修复 Qt6: 显式使用 statusBar() 指针
    QStatusBar *bar = statusBar();
    bar->addPermanentWidget(m_labelFile);
    bar->addPermanentWidget(new QLabel("|"));
    bar->addPermanentWidget(m_labelChars);
    bar->addPermanentWidget(new QLabel("|"));
    bar->addPermanentWidget(m_labelEncoding);
    bar->addPermanentWidget(new QLabel("|"));
    bar->addPermanentWidget(m_labelTime);

    resize(1200, 800);
    setWindowTitle("Windy NotePad");
}

void WindyNotePad::applyDarkStyle()
{
    QString darkCss = R"(
        QMainWindow { background-color: #1e1e1e; }
        QPlainTextEdit { 
            background-color: #252526; 
            color: #d4d4d4; 
            font-family: "Consolas", "Courier New", monospace;
            font-size: 14px;
            border: none;
        }
        QToolBar { background-color: #333333; border: none; spacing: 6px; }
        QToolButton { 
            background-color: #3c3c3c; color: white; 
            padding: 6px 18px; border-radius: 3px; 
            min-width: 80px;
        }
        QToolButton:hover { background-color: #4c4c4c; }
        QDockWidget { color: #cccccc; border: none; }
        QDockWidget::title { background-color: #333333; padding: 6px; }
        QListWidget { 
            background-color: #252526; color: #cccccc; 
            border: none; outline: none;
        }
        QListWidget::item { padding: 5px; }
        QListWidget::item:hover { background-color: #2a2d2e; }
        QStatusBar { background-color: #007acc; color: white; }
        QStatusBar::item { border: none; }
    )";
    
    // 修复 Qt6: 使用 QApplication::instance() 或直接 this->style()
    qApp->setStyleSheet(darkCss);
}

void WindyNotePad::openFile()
{
    if (!maybeSave()) return;

    QString path = QFileDialog::getOpenFileName(this, "打开文件", "", "所有文件 (*.*)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "错误", "无法打开文件");
        return;
    }

    QTextStream in(&file);
    m_textEdit->setPlainText(in.readAll());
    file.close();

    m_currentFile = path;
    m_labelFile->setText(QFileInfo(path).fileName());
    m_textEdit->document()->setModified(false);
    m_modified = false;
    setWindowTitle(QFileInfo(path).fileName() + " - Windy NotePad");
    addToRecent(path);
}

void WindyNotePad::saveFile()
{
    QString path = m_currentFile;
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(this, "保存文件", "", "所有文件 (*.*)");
    }
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "错误", "无法保存文件");
        return;
    }

    QTextStream out(&file);
    out << m_textEdit->toPlainText();
    file.close();

    m_currentFile = path;
    m_labelFile->setText(QFileInfo(path).fileName());
    m_textEdit->document()->setModified(false);
    m_modified = false;
    setWindowTitle(QFileInfo(path).fileName() + " - Windy NotePad");
    addToRecent(path);
}

void WindyNotePad::onRecentFileClicked(QListWidgetItem *item)
{
    if (!maybeSave()) return;

    QString path = item->data(Qt::UserRole).toString();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "错误", "文件已移动或删除");
        return;
    }
    
    QTextStream in(&file);
    m_textEdit->setPlainText(in.readAll());
    file.close();
    
    m_currentFile = path;
    m_labelFile->setText(QFileInfo(path).fileName());
    m_textEdit->document()->setModified(false);
    m_modified = false;
    setWindowTitle(QFileInfo(path).fileName() + " - Windy NotePad");
}

void WindyNotePad::updateStatusBar()
{
    m_labelChars->setText(QString("字符数: %1").arg(m_textEdit->toPlainText().length()));
}

void WindyNotePad::updateClock()
{
    m_labelTime->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
}

void WindyNotePad::loadRecentFiles()
{
    m_recentFiles = m_settings->value("recentFiles").toStringList();
    m_recentList->clear();
    for (const QString &path : m_recentFiles) {
        QListWidgetItem *item = new QListWidgetItem(m_recentList);
        item->setData(Qt::UserRole, path);

        QWidget *w = new QWidget();
        QHBoxLayout *lay = new QHBoxLayout(w);
        lay->setContentsMargins(4, 0, 4, 0);
        lay->setSpacing(2);

        QPushButton *btnName = new QPushButton(QFileInfo(path).fileName());
        btnName->setFlat(true);
        btnName->setToolTip(path);
        btnName->setCursor(Qt::PointingHandCursor);
        btnName->setStyleSheet(
            "QPushButton { text-align:left; color:#cccccc; border:none; padding:2px 4px; background:transparent; }"
            "QPushButton:hover { color:#ffffff; background:#2a2d2e; }");

        QPushButton *btnX = new QPushButton(QString::fromUtf8("\u2715"));
        btnX->setFixedSize(20, 20);
        btnX->setCursor(Qt::PointingHandCursor);
        btnX->setToolTip(QString::fromUtf8("\u4ece\u5217\u8868\u79fb\u9664"));
        btnX->setStyleSheet(
            "QPushButton { color:#666; border:none; background:transparent; font-size:13px; }"
            "QPushButton:hover { color:#ff4444; background:#3c1c1c; }");

        lay->addWidget(btnName, 1);
        lay->addWidget(btnX, 0);

        item->setSizeHint(QSize(0, 28));
        m_recentList->addItem(item);
        m_recentList->setItemWidget(item, w);

        connect(btnName, &QPushButton::clicked, this, [this, path]() {
            if (!maybeSave()) return;
            QFile f(path);
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QMessageBox::warning(this, QString::fromUtf8("\u9519\u8bef"), QString::fromUtf8("\u6587\u4ef6\u5df2\u79fb\u52a8\u6216\u5220\u9664"));
                return;
            }
            QTextStream in(&f);
            m_textEdit->setPlainText(in.readAll());
            f.close();
            m_currentFile = path;
            m_labelFile->setText(QFileInfo(path).fileName());
            m_textEdit->document()->setModified(false);
            m_modified = false;
            setWindowTitle(QFileInfo(path).fileName() + " - Windy NotePad");
        });

        connect(btnX, &QPushButton::clicked, this, [this, path]() {
            removeFromRecent(path);
        });
    }
}

void WindyNotePad::saveRecentFiles()
{
    m_settings->setValue("recentFiles", m_recentFiles);
}

void WindyNotePad::addToRecent(const QString &path)
{
    m_recentFiles.removeAll(path);
    m_recentFiles.prepend(path);
    if (m_recentFiles.size() > MAX_RECENT) m_recentFiles.removeLast();
    saveRecentFiles();
    loadRecentFiles();
}

void WindyNotePad::removeFromRecent(const QString &path)
{
    if (m_currentFile == path) {
        if (!maybeSave()) return;
        m_textEdit->clear();
        m_currentFile.clear();
        m_labelFile->setText(QString::fromUtf8("\u672a\u547d\u540d"));
        m_textEdit->document()->setModified(false);
        m_modified = false;
        setWindowTitle("Windy NotePad");
    }
    m_recentFiles.removeAll(path);
    saveRecentFiles();
    QTimer::singleShot(0, this, [this]() { loadRecentFiles(); });
}

bool WindyNotePad::maybeSave()
{
    if (!m_modified) return true;

    QString name = m_currentFile.isEmpty() ? QString("未命名") : QFileInfo(m_currentFile).fileName();
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("保存提示");
    msgBox.setText(QString("文件 \"%1\" 已修改，是否保存？").arg(name));
    QPushButton *btnSave = msgBox.addButton("保存", QMessageBox::AcceptRole);
    QPushButton *btnDiscard = msgBox.addButton("不保存", QMessageBox::DestructiveRole);
    QPushButton *btnCancel = msgBox.addButton("取消", QMessageBox::RejectRole);
    msgBox.setDefaultButton(btnSave);
    msgBox.exec();

    QAbstractButton *clicked = msgBox.clickedButton();
    if (clicked == static_cast<QAbstractButton*>(btnSave)) {
        saveFile();
        return true;
    } else if (clicked == static_cast<QAbstractButton*>(btnDiscard)) {
        return true;
    }
    return false; // Cancel
}

void WindyNotePad::closeCurrentFile()
{
    if (!maybeSave()) return;

    m_textEdit->clear();
    m_currentFile.clear();
    m_labelFile->setText("未命名");
    m_textEdit->document()->setModified(false);
    m_modified = false;
    setWindowTitle("Windy NotePad");
}

void WindyNotePad::closeEvent(QCloseEvent *event)
{
    if (maybeSave()) {
        event->accept();
    } else {
        event->ignore();
    }
}