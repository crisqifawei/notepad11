#pragma once

#include <QHash>
#include <QIcon>
#include <QList>
#include <QMainWindow>

#include "FindReplaceDialog.h"

class QsciScintilla;
class QTabWidget;
class QListWidget;
class UpdateChecker;
class QListWidgetItem;
class QDockWidget;

struct TabState
{
    QString filePath;
    QString encodingName;
    bool modified = false;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void openPaths(const QStringList &paths);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void newFile();
    void openFile();
    bool saveFile();
    bool saveFileAs();
    bool closeTab(int index);
    void showFindDialog();
    void showReplaceDialog();
    void onFindRequested(const QString &text, const SearchOptions &opts);
    void onFindAllRequested(const QString &text, const SearchOptions &opts);
    void onReplaceRequested(const QString &text, const QString &replacement, const SearchOptions &opts);
    void onReplaceAllRequested(const QString &text, const QString &replacement, const SearchOptions &opts);
    void onResultActivated(QListWidgetItem *item);
    void toggleDarkMode(bool enabled);
    void updateStatus(int line, int index);
    void about();
    void checkForUpdates();
    void onUpdateAvailable(const QString &version, const QString &url, const QString &notes);

private:
    void createActions();
    void createMenus();
    void createToolBar();
    void loadToolbarIcons();
    void setupUi();
    QsciScintilla *createEditor();
    QsciScintilla *currentEditor() const;
    void applyTheme(QsciScintilla *editor);
    void ensureFindDialog();
    bool maybeSaveEditor(QsciScintilla *editor);
    bool loadFile(QsciScintilla *editor, const QString &path);
    bool writeFile(QsciScintilla *editor, const QString &path);
    void applyLexer(QsciScintilla *editor, const QString &path);
    void setupContextMenu(QsciScintilla *editor);
    void highlightAll(QsciScintilla *editor, const QColor &color);
    void clearHighlight(QsciScintilla *editor);
    void updateTitle();
    void updateTabLabel(QsciScintilla *editor);

    QTabWidget *tabs_ = nullptr;
    QListWidget *results_ = nullptr;
    QDockWidget *resultsDock_ = nullptr;
    FindReplaceDialog *findDlg_ = nullptr;
    UpdateChecker *updater_ = nullptr;
    QHash<QsciScintilla *, TabState> states_;
    QHash<int, QIcon> toolbarIcons_;
    bool dark_ = false;

    QAction *newAct_ = nullptr;
    QAction *openAct_ = nullptr;
    QAction *saveAct_ = nullptr;
    QAction *saveAsAct_ = nullptr;
    QAction *closeAct_ = nullptr;
    QAction *undoAct_ = nullptr;
    QAction *redoAct_ = nullptr;
    QAction *findAct_ = nullptr;
    QAction *replaceAct_ = nullptr;
    QAction *darkAct_ = nullptr;
};
