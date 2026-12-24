#pragma once

#include <functional>

#include <QFont>
#include <QHash>
#include <QIcon>
#include <QList>
#include <QMainWindow>

#include "FindReplaceDialog.h"

class QAction;
class QActionGroup;
class QDragEnterEvent;
class QDropEvent;
class QLabel;
class QMenu;
class QsciLexer;
class QsciScintilla;
class QTabWidget;
class QListWidget;
class QTimer;
class QToolBar;
class QToolButton;
class QTranslator;
class UpdateChecker;
class QListWidgetItem;
class QDockWidget;

struct TabState
{
    QString filePath;
    QString encodingName;
    QString lexerName;          // 空 = 按扩展名自动识别
    bool modified = false;      // 文本修改 (Scintilla save point)
    bool metaModified = false;  // 编码等非文本属性被修改
};

// 视图/编辑选项，持久化到 QSettings，并应用到所有编辑器。
struct EditorSettings
{
    bool wordWrap = false;
    bool longLineMarker = false;
    int longLineColumn = 80;
    bool indentGuides = true;
    bool wrapSymbols = false;
    bool showBlanks = false;
    bool showEol = false;
    bool braceMatching = true;
    bool caretLine = true;
    bool lineNumbers = true;
    bool bookmarkMargin = true;
    bool folding = true;
    bool tabsAsSpaces = true;
    int tabWidth = 4;
    bool autoIndent = true;
    int zoom = 0;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void openPaths(const QStringList &paths);

protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void newFile();
    void openFile();
    bool saveFile();
    bool saveFileAs();
    void saveCopy();
    void revertFile();
    bool closeTab(int index);
    void printFile();
    void showFindDialog();
    void showReplaceDialog();
    void findNext();
    void findPrevious();
    void findSelected(bool forward);
    void replaceNext();
    void gotoLine();
    void onFindRequested(const QString &text, const SearchOptions &opts);
    void onFindAllRequested(const QString &text, const SearchOptions &opts);
    void onReplaceRequested(const QString &text, const QString &replacement, const SearchOptions &opts);
    void onReplaceAllRequested(const QString &text, const QString &replacement, const SearchOptions &opts);
    void onResultActivated(QListWidgetItem *item);
    void refreshStatus();
    void about();
    void checkForUpdates();
    void onUpdateAvailable(const QString &version, const QString &url, const QString &notes);

private:
    void createMenus();
    void retranslateUi();
    void setLanguage(const QString &lang);
    void createToolBar();
    void createStatusBar();
    int toolbarIconCellPx() const;
    int toolbarIconSize() const;
    void loadToolbarIcons();
    void updateToolbarStates();
    void setupUi();
    void loadSettings();
    void saveSettings() const;
    QAction *makeAction(QMenu *menu, const QString &text, const QKeySequence &shortcut,
                        const std::function<void()> &fn, int iconIndex = -1);
    QAction *makeToggle(QMenu *menu, const QString &text, const QKeySequence &shortcut, bool *setting,
                        int iconIndex = -1);
    QsciScintilla *createEditor();
    QsciScintilla *currentEditor() const;
    QsciScintilla *findOpenEditor(const QString &path) const;
    void applyTheme(QsciScintilla *editor);
    void applyAppTheme();
    void applyEditorSettings(QsciScintilla *editor);
    void applyEditorSettingsToAll();
    void updateLineNumberWidth(QsciScintilla *editor);
    void ensureFindDialog();
    bool findInEditor(QsciScintilla *editor, const QString &text, const SearchOptions &opts, bool forward);
    bool maybeSaveEditor(QsciScintilla *editor);
    bool loadFile(QsciScintilla *editor, const QString &path, const QString &forcedEncoding = QString());
    bool writeFile(QsciScintilla *editor, const QString &path, bool keepAsCurrent = true);
    void applyLexer(QsciScintilla *editor);
    QString lexerDisplayName(QsciScintilla *editor) const;
    QString lineCommentPrefix(QsciScintilla *editor) const;
    bool streamCommentDelimiters(QsciScintilla *editor, QString *open, QString *close) const;
    QString eolString(QsciScintilla *editor) const;
    void setEolMode(int mode);
    void setDocumentEncoding(const QString &encoding);
    void reloadWithEncoding(const QString &encoding);
    void transformSelection(const std::function<QString(const QString &)> &fn);
    void transformLines(const std::function<QString(const QString &, const QString &)> &fn,
                        bool wholeDocumentWithoutSelection = true);
    void toggleStreamComment();
    void insertText(const QString &text);
    void setupContextMenu(QsciScintilla *editor);
    void highlightAll(QsciScintilla *editor, const QColor &color);
    void clearHighlight(QsciScintilla *editor);
    void toggleBookmark();
    void gotoBookmark(bool forward);
    void addRecentFile(const QString &path);
    void rebuildRecentMenu();
    void rebuildFavoritesMenu();
    void rebuildEncodingMenus();
    void rebuildSyntaxMenu();
    void showDocumentStatistics();
    void openContainingFolder();
    void executeDocument();
    void copyPathToClipboard(int kind);
    bool isDirty(QsciScintilla *editor) const;
    void updateTitle();
    void updateTabLabel(QsciScintilla *editor);
    void scheduleStatus();

    QTabWidget *tabs_ = nullptr;
    QListWidget *results_ = nullptr;
    QDockWidget *resultsDock_ = nullptr;
    FindReplaceDialog *findDlg_ = nullptr;
    UpdateChecker *updater_ = nullptr;
    QTranslator *translator_ = nullptr;
    QToolBar *toolbar_ = nullptr;
    QToolButton *syntaxToolButton_ = nullptr;
    QHash<QsciScintilla *, TabState> states_;
    QHash<int, QIcon> toolbarIcons_;
    QHash<int, QAction *> toolbarActions_;
    EditorSettings settings_;
    QFont font_;
    bool dark_ = false;
    bool alwaysOnTop_ = false;
    bool toolbarVisible_ = true;
    bool statusbarVisible_ = true;
    QString defaultStyleName_;

    QString lastFindText_;
    QString lastReplaceText_;
    SearchOptions lastFindOpts_;
    QStringList recentFiles_;
    QStringList favorites_;

    QMenu *recentMenu_ = nullptr;
    QMenu *favoritesMenu_ = nullptr;
    QMenu *setEncodingMenu_ = nullptr;
    QMenu *reloadEncodingMenu_ = nullptr;
    QMenu *eolMenu_ = nullptr;
    QMenu *syntaxMenu_ = nullptr;
    QAction *darkAct_ = nullptr;
    QAction *toolbarAct_ = nullptr;
    QAction *statusbarAct_ = nullptr;
    QAction *onTopAct_ = nullptr;

    QLabel *pathLabel_ = nullptr;
    QLabel *eolLabel_ = nullptr;
    QLabel *lexerLabel_ = nullptr;
    QLabel *encodingLabel_ = nullptr;
    QLabel *positionLabel_ = nullptr;
    QLabel *countLabel_ = nullptr;
    QTimer *statusTimer_ = nullptr;
};
