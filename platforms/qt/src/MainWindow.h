#pragma once

#include <QMainWindow>

#include "FindReplaceDialog.h"

class QsciScintilla;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void newFile();
    void openFile();
    bool saveFile();
    bool saveFileAs();
    void showFindDialog();
    void showReplaceDialog();
    void onFindRequested(const QString &text, const SearchOptions &opts);
    void onReplaceRequested(const QString &text, const QString &replacement, const SearchOptions &opts);
    void onReplaceAllRequested(const QString &text, const QString &replacement, const SearchOptions &opts);
    void toggleDarkMode(bool enabled);
    void updateStatus(int line, int index);
    void about();

private:
    void createActions();
    void createMenus();
    void createToolBar();
    void setupEditor();
    void applyTheme();
    void ensureFindDialog();
    bool maybeSave();
    bool loadFile(const QString &path);
    bool writeFile(const QString &path);
    void applyLexer(const QString &path);
    void updateTitle();

    QsciScintilla *editor_ = nullptr;
    FindReplaceDialog *findDlg_ = nullptr;
    QString currentFile_;
    QString encodingName_;
    bool isModified_ = false;
    bool dark_ = false;

    QAction *newAct_ = nullptr;
    QAction *openAct_ = nullptr;
    QAction *saveAct_ = nullptr;
    QAction *saveAsAct_ = nullptr;
    QAction *undoAct_ = nullptr;
    QAction *redoAct_ = nullptr;
    QAction *findAct_ = nullptr;
    QAction *replaceAct_ = nullptr;
    QAction *darkAct_ = nullptr;
};
