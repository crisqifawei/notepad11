#include "MainWindow.h"

#include "UpdateChecker.h"

#include <QAction>
#include <QCloseEvent>
#include <QColor>
#include <QColorDialog>
#include <QDesktopServices>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QImage>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QStatusBar>
#include <QStringConverter>
#include <QSvgRenderer>
#include <QTabWidget>
#include <QTimer>
#include <QToolBar>
#include <QUrl>

#include <Qsci/qsciscintilla.h>
#include <Qsci/qscilexercpp.h>
#include <Qsci/qscilexerpython.h>
#include <Qsci/qscilexerjavascript.h>
#include <Qsci/qscilexerhtml.h>
#include <Qsci/qscilexercss.h>
#include <Qsci/qscilexerjson.h>
#include <Qsci/qscilexerxml.h>
#include <Qsci/qscilexersql.h>
#include <Qsci/qscilexerbash.h>
#include <Qsci/qscilexermarkdown.h>
#include <Qsci/qscilexeryaml.h>
#include <Qsci/qscilexerjava.h>
#include <Qsci/qscilexercsharp.h>
#include <Qsci/qscilexerruby.h>
#include <Qsci/qscilexerperl.h>
#include <Qsci/qscilexerlua.h>
#include <Qsci/qscilexerproperties.h>
#include <Qsci/qscilexerdiff.h>
#include <Qsci/qscilexermakefile.h>
#include <Qsci/qscilexerbatch.h>
#include <Qsci/qscilexercmake.h>

namespace {

constexpr int kHighlightIndicator = 16;

QsciLexer *createLexerFor(const QString &suffix)
{
    if (suffix == QLatin1String("c") || suffix == QLatin1String("cc") ||
        suffix == QLatin1String("cpp") || suffix == QLatin1String("cxx") ||
        suffix == QLatin1String("h") || suffix == QLatin1String("hh") ||
        suffix == QLatin1String("hpp") || suffix == QLatin1String("hxx")) {
        return new QsciLexerCPP;
    }
    if (suffix == QLatin1String("py")) return new QsciLexerPython;
    if (suffix == QLatin1String("js") || suffix == QLatin1String("mjs")) return new QsciLexerJavaScript;
    if (suffix == QLatin1String("html") || suffix == QLatin1String("htm")) return new QsciLexerHTML;
    if (suffix == QLatin1String("css")) return new QsciLexerCSS;
    if (suffix == QLatin1String("json")) return new QsciLexerJSON;
    if (suffix == QLatin1String("xml") || suffix == QLatin1String("svg")) return new QsciLexerXML;
    if (suffix == QLatin1String("sql")) return new QsciLexerSQL;
    if (suffix == QLatin1String("sh") || suffix == QLatin1String("bash") ||
        suffix == QLatin1String("zsh")) return new QsciLexerBash;
    if (suffix == QLatin1String("md") || suffix == QLatin1String("markdown")) return new QsciLexerMarkdown;
    if (suffix == QLatin1String("yml") || suffix == QLatin1String("yaml")) return new QsciLexerYAML;
    if (suffix == QLatin1String("java")) return new QsciLexerJava;
    if (suffix == QLatin1String("cs")) return new QsciLexerCSharp;
    if (suffix == QLatin1String("rb")) return new QsciLexerRuby;
    if (suffix == QLatin1String("pl") || suffix == QLatin1String("pm")) return new QsciLexerPerl;
    if (suffix == QLatin1String("lua")) return new QsciLexerLua;
    if (suffix == QLatin1String("properties") || suffix == QLatin1String("ini") ||
        suffix == QLatin1String("cfg")) return new QsciLexerProperties;
    if (suffix == QLatin1String("diff") || suffix == QLatin1String("patch")) return new QsciLexerDiff;
    if (suffix == QLatin1String("mak") || suffix == QLatin1String("mk")) return new QsciLexerMakefile;
    if (suffix == QLatin1String("bat") || suffix == QLatin1String("cmd")) return new QsciLexerBatch;
    if (suffix == QLatin1String("cmake")) return new QsciLexerCMake;
    return nullptr;
}

QsciScintilla::EolMode detectEol(const QString &text)
{
    if (text.contains(QStringLiteral("\r\n")))
        return QsciScintilla::EolWindows;
    if (text.contains(QLatin1Char('\r')))
        return QsciScintilla::EolMac;
    return QsciScintilla::EolUnix;
}

QString decodeText(QByteArray data, QString *encodingOut)
{
    if (data.startsWith(QByteArrayLiteral("\xEF\xBB\xBF"))) {
        *encodingOut = QStringLiteral("UTF-8 BOM");
        data.remove(0, 3);
        return QString::fromUtf8(data);
    }
    if (data.startsWith(QByteArrayLiteral("\xFF\xFE"))) {
        *encodingOut = QStringLiteral("UTF-16 LE");
        QStringDecoder dec(QStringConverter::Utf16LE);
        return dec.decode(data.mid(2));
    }
    if (data.startsWith(QByteArrayLiteral("\xFE\xFF"))) {
        *encodingOut = QStringLiteral("UTF-16 BE");
        QStringDecoder dec(QStringConverter::Utf16BE);
        return dec.decode(data.mid(2));
    }

    QStringDecoder utf8(QStringConverter::Utf8);
    QString text = utf8.decode(data);
    if (!utf8.hasError()) {
        *encodingOut = QStringLiteral("UTF-8");
        return text;
    }

    *encodingOut = QStringLiteral("ISO-8859-1");
    return QString::fromLatin1(data);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
    loadToolbarIcons();
    createActions();
    createMenus();
    createToolBar();
    resize(1100, 760);

    updater_ = new UpdateChecker(this);
    connect(updater_, &UpdateChecker::updateAvailable, this, &MainWindow::onUpdateAvailable);
    // 启动后稍作延迟再检查，避免阻塞主窗口显示。
    QTimer::singleShot(1000, this, &MainWindow::checkForUpdates);
}

void MainWindow::setupUi()
{
    tabs_ = new QTabWidget(this);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    tabs_->setDocumentMode(true);
    setCentralWidget(tabs_);

    connect(tabs_, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int) {
        updateTitle();
        if (QsciScintilla *editor = currentEditor()) {
            int line = 0, index = 0;
            editor->getCursorPosition(&line, &index);
            updateStatus(line, index);
        }
    });

    results_ = new QListWidget(this);
    resultsDock_ = new QDockWidget(tr("Search Results"), this);
    resultsDock_->setObjectName(QStringLiteral("searchResultsDock"));
    resultsDock_->setWidget(results_);
    resultsDock_->setAllowedAreas(Qt::BottomDockWidgetArea);
    addDockWidget(Qt::BottomDockWidgetArea, resultsDock_);
    resultsDock_->hide();
    connect(results_, &QListWidget::itemClicked, this, &MainWindow::onResultActivated);

    newFile();
}

QsciScintilla *MainWindow::createEditor()
{
    auto *editor = new QsciScintilla;

    editor->setUtf8(true);
    editor->setFont(QFont(QStringLiteral("Menlo"), 12));
    editor->setTabWidth(4);
    editor->setIndentationWidth(4);
    editor->setIndentationsUseTabs(false);
    editor->setAutoIndent(true);
    editor->setBraceMatching(QsciScintilla::SloppyBraceMatch);
    editor->setWrapMode(QsciScintilla::WrapNone);

    editor->setMarginType(0, QsciScintilla::NumberMargin);
    editor->setMarginWidth(0, QStringLiteral("00000"));
    editor->setMarginLineNumbers(0, true);

    editor->setFolding(QsciScintilla::BoxedTreeFoldStyle);
    editor->setMarginSensitivity(2, true);

    editor->setCaretLineVisible(true);

    connect(editor, &QsciScintilla::modificationChanged, this, [this, editor](bool m) {
        states_[editor].modified = m;
        updateTabLabel(editor);
        updateTitle();
    });
    connect(editor, &QsciScintilla::cursorPositionChanged, this, [this, editor](int line, int index) {
        if (editor == currentEditor())
            updateStatus(line, index);
    });

    setupContextMenu(editor);

    return editor;
}

QsciScintilla *MainWindow::currentEditor() const
{
    return qobject_cast<QsciScintilla *>(tabs_->currentWidget());
}

void MainWindow::applyTheme(QsciScintilla *editor)
{
    // 亮色沿用原 Qt 版配色; 暗色继承原版 res/StdDarkModeScheme.ini 的
    // "NewSombra" 主题 [Common Base] 配色。
    const QColor fg = dark_ ? QColor(QStringLiteral("#DEDEDE")) : QColor(QStringLiteral("#000000"));
    const QColor bg = dark_ ? QColor(QStringLiteral("#141414")) : QColor(QStringLiteral("#ffffff"));
    const QColor marginFg = dark_ ? QColor(QStringLiteral("#A5FAFA")) : QColor(QStringLiteral("#808080"));
    const QColor marginBg = dark_ ? QColor(QStringLiteral("#454545")) : QColor(QStringLiteral("#f7f7f7"));
    // 原版 Current Line Background = back:#F2F20D; alpha:50, 在 #141414 上混合后约 #404013。
    const QColor caretBg = dark_ ? QColor(QStringLiteral("#404013")) : QColor(QStringLiteral("#f0f0f0"));
    const QColor selFg = dark_ ? QColor(QStringLiteral("#F2460D")) : QColor(QStringLiteral("#ffffff"));
    const QColor selBg = dark_ ? QColor(QStringLiteral("#4F51E0")) : QColor(QStringLiteral("#3d78c2"));

    editor->setColor(fg);
    editor->setPaper(bg);
    editor->setMarginsForegroundColor(marginFg);
    editor->setMarginsBackgroundColor(marginBg);
    editor->setCaretLineBackgroundColor(caretBg);
    editor->setSelectionForegroundColor(selFg);
    editor->setSelectionBackgroundColor(selBg);
    editor->setMatchedBraceForegroundColor(dark_ ? QColor(QStringLiteral("#0DF145")) : QColor(QStringLiteral("#ff0000")));
    editor->setMatchedBraceBackgroundColor(dark_ ? QColor(QStringLiteral("#3d3d3d")) : QColor(QStringLiteral("#e0e0e0")));

    if (QsciLexer *lexer = editor->lexer()) {
        lexer->setDefaultColor(fg);
        lexer->setDefaultPaper(bg);
        // 学习原生版 src/Styles.c：对每个 lexer style 都显式设置背景色，
        // 避免某些 style 保留 Scintilla 默认的深色背景（浅色主题下出现黑色块）。
        for (int style = 0; style < 128; ++style) {
            if (style != 0 && lexer->description(style).isEmpty())
                continue;
            lexer->setPaper(bg, style);
            if (dark_) {
                // 暗色主题下把各 style 的深色默认前景提亮，保留色相区分。
                const QColor c = lexer->defaultColor(style);
                int h, s, l, a;
                c.getHsl(&h, &s, &l, &a);
                if (l < 140) {
                    l = 140 + (l * 80) / 140;
                    lexer->setColor(QColor::fromHsl(h, s, l, a), style);
                }
            }
        }
    }
}

void MainWindow::createActions()
{
    newAct_ = new QAction(tr("&New"), this);
    newAct_->setShortcut(QKeySequence::New);
    newAct_->setIcon(toolbarIcons_.value(0));
    connect(newAct_, &QAction::triggered, this, &MainWindow::newFile);

    openAct_ = new QAction(tr("&Open..."), this);
    openAct_->setShortcut(QKeySequence::Open);
    openAct_->setIcon(toolbarIcons_.value(1));
    connect(openAct_, &QAction::triggered, this, &MainWindow::openFile);

    saveAct_ = new QAction(tr("&Save"), this);
    saveAct_->setShortcut(QKeySequence::Save);
    saveAct_->setIcon(toolbarIcons_.value(3));
    connect(saveAct_, &QAction::triggered, this, [this] { saveFile(); });

    saveAsAct_ = new QAction(tr("Save &As..."), this);
    saveAsAct_->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAct_, &QAction::triggered, this, [this] { saveFileAs(); });

    closeAct_ = new QAction(tr("&Close Tab"), this);
    closeAct_->setShortcut(QKeySequence::Close);
    connect(closeAct_, &QAction::triggered, this, [this] { closeTab(tabs_->currentIndex()); });

    undoAct_ = new QAction(tr("&Undo"), this);
    undoAct_->setShortcut(QKeySequence::Undo);
    undoAct_->setIcon(toolbarIcons_.value(4));
    connect(undoAct_, &QAction::triggered, this, [this] {
        if (currentEditor()) currentEditor()->undo();
    });

    redoAct_ = new QAction(tr("&Redo"), this);
    redoAct_->setShortcut(QKeySequence::Redo);
    redoAct_->setIcon(toolbarIcons_.value(5));
    connect(redoAct_, &QAction::triggered, this, [this] {
        if (currentEditor()) currentEditor()->redo();
    });

    findAct_ = new QAction(tr("&Find..."), this);
    findAct_->setShortcut(QKeySequence::Find);
    findAct_->setIcon(toolbarIcons_.value(9));
    connect(findAct_, &QAction::triggered, this, &MainWindow::showFindDialog);

    replaceAct_ = new QAction(tr("&Replace..."), this);
    connect(replaceAct_, &QAction::triggered, this, &MainWindow::showReplaceDialog);

    darkAct_ = new QAction(tr("&Dark Mode"), this);
    darkAct_->setCheckable(true);
    connect(darkAct_, &QAction::toggled, this, &MainWindow::toggleDarkMode);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    fileMenu->addAction(newAct_);
    fileMenu->addAction(openAct_);
    fileMenu->addAction(saveAct_);
    fileMenu->addAction(saveAsAct_);
    fileMenu->addSeparator();
    fileMenu->addAction(closeAct_);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("&Quit"), QKeySequence::Quit, this, &QWidget::close);

    QMenu *editMenu = menuBar()->addMenu(tr("&Edit"));
    editMenu->addAction(undoAct_);
    editMenu->addAction(redoAct_);
    editMenu->addSeparator();
    editMenu->addAction(tr("Cu&t"), QKeySequence::Cut, [this] {
        if (currentEditor()) currentEditor()->cut();
    });
    editMenu->addAction(tr("&Copy"), QKeySequence::Copy, [this] {
        if (currentEditor()) currentEditor()->copy();
    });
    editMenu->addAction(tr("&Paste"), QKeySequence::Paste, [this] {
        if (currentEditor()) currentEditor()->paste();
    });
    editMenu->addAction(tr("Select &All"), QKeySequence::SelectAll, [this] {
        if (currentEditor()) currentEditor()->selectAll();
    });
    editMenu->addSeparator();
    editMenu->addAction(findAct_);
    editMenu->addAction(replaceAct_);

    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));
    viewMenu->addAction(darkAct_);

    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(tr("Check for &Updates..."), this, &MainWindow::checkForUpdates);
    helpMenu->addSeparator();
    helpMenu->addAction(tr("&About Notepad11"), this, &MainWindow::about);
}

void MainWindow::createToolBar()
{
    QToolBar *toolbar = addToolBar(tr("Main"));
    toolbar->setMovable(false);
    toolbar->setIconSize(QSize(24, 24));
    toolbar->addAction(newAct_);
    toolbar->addAction(openAct_);
    toolbar->addAction(saveAct_);
    toolbar->addSeparator();
    toolbar->addAction(undoAct_);
    toolbar->addAction(redoAct_);
    toolbar->addSeparator();
    toolbar->addAction(findAct_);
}

void MainWindow::loadToolbarIcons()
{
    // 工具栏图标改为矢量 SVG (assets/icons/*.svg), 经 QSvgRenderer 光栅化。
    // 原版只有 24px 位图, 在 Retina (2x) 屏上会被 Qt 放大导致模糊; SVG 可按
    // 目标像素密度重新渲染, 因此同时生成 1x 与 2x 两张 QPixmap, 让 QIcon 在
    // 不同 DPR 屏幕上都能保持锐利。
    static const struct { int index; const char *path; } kIcons[] = {
        { 0, ":/icons/new.svg" },
        { 1, ":/icons/open.svg" },
        { 3, ":/icons/save.svg" },
        { 4, ":/icons/undo.svg" },
        { 5, ":/icons/redo.svg" },
        { 9, ":/icons/find.svg" },
    };

    constexpr int kLogicalSize = 24;
    for (const auto &entry : kIcons) {
        QSvgRenderer renderer(QString::fromLatin1(entry.path));
        if (!renderer.isValid())
            continue;

        QIcon icon;
        for (const qreal dpr : { 1.0, 2.0 }) {
            const int px = qRound(kLogicalSize * dpr);
            QPixmap pixmap(px, px);
            pixmap.setDevicePixelRatio(dpr);
            pixmap.fill(Qt::transparent);
            QPainter painter(&pixmap);
            renderer.render(&painter, QRectF(0, 0, kLogicalSize, kLogicalSize));
            painter.end();
            icon.addPixmap(pixmap);
        }
        toolbarIcons_.insert(entry.index, icon);
    }
}

void MainWindow::newFile()
{
    QsciScintilla *editor = createEditor();
    states_.insert(editor, TabState());
    applyTheme(editor);
    tabs_->addTab(editor, tr("Untitled"));
    tabs_->setCurrentWidget(editor);
    updateTitle();
}

void MainWindow::openFile()
{
    const QStringList paths = QFileDialog::getOpenFileNames(
        this, tr("Open File"), QString(),
        tr("All Files (*);;Text Files (*.txt *.md *.c *.cpp *.h *.py *.js *.json *.xml *.html *.css *.yml)"));
    if (paths.isEmpty())
        return;
    openPaths(paths);
}

void MainWindow::openPaths(const QStringList &paths)
{
    for (const QString &path : paths) {
        QsciScintilla *editor = createEditor();
        states_.insert(editor, TabState());
        if (!loadFile(editor, path)) {
            states_.remove(editor);
            delete editor;
            continue;
        }
        states_[editor].filePath = path;
        applyLexer(editor, path);
        applyTheme(editor);
        tabs_->addTab(editor, QFileInfo(path).fileName());
        tabs_->setCurrentWidget(editor);
        updateTabLabel(editor);
    }
    updateTitle();
}

bool MainWindow::saveFile()
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return false;
    if (states_[editor].filePath.isEmpty())
        return saveFileAs();
    return writeFile(editor, states_[editor].filePath);
}

bool MainWindow::saveFileAs()
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return false;
    const QString path = QFileDialog::getSaveFileName(this, tr("Save As"), QString(), tr("All Files (*)"));
    if (path.isEmpty())
        return false;
    states_[editor].filePath = path;
    applyLexer(editor, path);
    updateTabLabel(editor);
    updateTitle();
    return writeFile(editor, path);
}

bool MainWindow::closeTab(int index)
{
    QsciScintilla *editor = qobject_cast<QsciScintilla *>(tabs_->widget(index));
    if (!editor)
        return true;
    if (!maybeSaveEditor(editor))
        return false;
    tabs_->removeTab(index);
    states_.remove(editor);
    delete editor;
    if (tabs_->count() == 0)
        newFile();
    updateTitle();
    return true;
}

bool MainWindow::maybeSaveEditor(QsciScintilla *editor)
{
    if (!states_[editor].modified)
        return true;
    const auto ret = QMessageBox::warning(
        this, tr("Notepad11"),
        tr("The document has been modified.\nDo you want to save your changes?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (ret == QMessageBox::Cancel)
        return false;
    if (ret == QMessageBox::Save) {
        if (states_[editor].filePath.isEmpty()) {
            tabs_->setCurrentWidget(editor);
            return saveFileAs();
        }
        return writeFile(editor, states_[editor].filePath);
    }
    return true;
}

bool MainWindow::loadFile(QsciScintilla *editor, const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Notepad11"), tr("Cannot open file:\n%1").arg(path));
        return false;
    }

    const QByteArray data = file.readAll();
    const QString text = decodeText(data, &states_[editor].encodingName);
    const QsciScintilla::EolMode eol = detectEol(text);
    editor->setEolMode(eol);
    editor->setText(text);
    editor->setModified(false);
    return true;
}

bool MainWindow::writeFile(QsciScintilla *editor, const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("Notepad11"), tr("Cannot write file:\n%1").arg(path));
        return false;
    }
    file.write(editor->text().toUtf8());
    file.close();
    editor->setModified(false);
    updateTitle();
    statusBar()->showMessage(tr("Saved %1").arg(path), 3000);
    return true;
}

void MainWindow::applyLexer(QsciScintilla *editor, const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    QsciLexer *lexer = createLexerFor(suffix);
    editor->setLexer(lexer);
    if (lexer) {
        lexer->setDefaultFont(editor->font());
        applyTheme(editor);
        // loadFile 先 setText 再 setLexer，需显式触发重新着色才能立即高亮。
        editor->recolor(0, editor->length());
    }
}

void MainWindow::setupContextMenu(QsciScintilla *editor)
{
    editor->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(editor, &QWidget::customContextMenuRequested, this, [this, editor](const QPoint &pos) {
        QMenu *menu = editor->createStandardContextMenu();
        menu->addSeparator();
        QMenu *hl = menu->addMenu(tr("Highlight all occurrences"));

        const struct { const char *label; const char *color; } presets[] = {
            {"Yellow", "#ffeb3b"},
            {"Green",  "#8bc34a"},
            {"Cyan",   "#4dd0e1"},
            {"Red",    "#ef5350"},
            {"Orange", "#ff9800"},
            {"Violet", "#ab47bc"},
        };
        for (const auto &p : presets) {
            hl->addAction(tr(p.label), [this, editor, p] {
                highlightAll(editor, QColor(QString::fromLatin1(p.color)));
            });
        }

        hl->addSeparator();
        hl->addAction(tr("Custom color..."), [this, editor] {
            const QColor c = QColorDialog::getColor(
                QColor(QStringLiteral("#ffeb3b")), this, tr("Highlight color"));
            if (c.isValid())
                highlightAll(editor, c);
        });
        hl->addSeparator();
        hl->addAction(tr("Clear highlight"), [this, editor] { clearHighlight(editor); });

        menu->exec(editor->mapToGlobal(pos));
        delete menu;
    });
}

void MainWindow::highlightAll(QsciScintilla *editor, const QColor &color)
{
    const QString sel = editor->selectedText();
    if (sel.isEmpty())
        return;

    int origLineFrom = 0, origIndexFrom = 0, origLineTo = 0, origIndexTo = 0;
    editor->getSelection(&origLineFrom, &origIndexFrom, &origLineTo, &origIndexTo);

    clearHighlight(editor);
    editor->indicatorDefine(QsciScintilla::RoundBoxIndicator, kHighlightIndicator);
    editor->setIndicatorForegroundColor(color, kHighlightIndicator);
    editor->SendScintilla(QsciScintilla::SCI_INDICSETALPHA, kHighlightIndicator, 120);

    editor->setCursorPosition(0, 0);
    bool found = editor->findFirst(sel, false, true, false, false, true);
    while (found) {
        int lineFrom = 0, indexFrom = 0, lineTo = 0, indexTo = 0;
        editor->getSelection(&lineFrom, &indexFrom, &lineTo, &indexTo);
        editor->fillIndicatorRange(lineFrom, indexFrom, lineTo, indexTo, kHighlightIndicator);
        found = editor->findNext();
    }

    editor->setSelection(origLineFrom, origIndexFrom, origLineTo, origIndexTo);
}

void MainWindow::clearHighlight(QsciScintilla *editor)
{
    const int lastLine = editor->lines() - 1;
    editor->clearIndicatorRange(0, 0, lastLine, editor->lineLength(lastLine), kHighlightIndicator);
}

void MainWindow::ensureFindDialog()
{
    if (findDlg_)
        return;
    findDlg_ = new FindReplaceDialog(this);
    connect(findDlg_, &FindReplaceDialog::findRequested, this, &MainWindow::onFindRequested);
    connect(findDlg_, &FindReplaceDialog::findAllRequested, this, &MainWindow::onFindAllRequested);
    connect(findDlg_, &FindReplaceDialog::replaceRequested, this, &MainWindow::onReplaceRequested);
    connect(findDlg_, &FindReplaceDialog::replaceAllRequested, this, &MainWindow::onReplaceAllRequested);
}

void MainWindow::showFindDialog()
{
    ensureFindDialog();
    if (currentEditor() && currentEditor()->hasSelectedText())
        findDlg_->setFindText(currentEditor()->selectedText());
    findDlg_->setFindOnly(true);
    findDlg_->show();
    findDlg_->raise();
    findDlg_->activateWindow();
}

void MainWindow::showReplaceDialog()
{
    ensureFindDialog();
    if (currentEditor() && currentEditor()->hasSelectedText())
        findDlg_->setFindText(currentEditor()->selectedText());
    findDlg_->setFindOnly(false);
    findDlg_->show();
    findDlg_->raise();
    findDlg_->activateWindow();
}

void MainWindow::onFindRequested(const QString &text, const SearchOptions &opts)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || text.isEmpty())
        return;
    const bool found = editor->findFirst(text, opts.regex, opts.caseSensitive, opts.wholeWord, opts.wrap, true);
    if (!found)
        statusBar()->showMessage(tr("Text not found"), 3000);
}

void MainWindow::onFindAllRequested(const QString &text, const SearchOptions &opts)
{
    QsciScintilla *editor = currentEditor();
    results_->clear();
    if (!editor || text.isEmpty()) {
        resultsDock_->show();
        return;
    }

    int origLine = 0, origIndex = 0;
    editor->getCursorPosition(&origLine, &origIndex);

    editor->setCursorPosition(0, 0);
    int count = 0;
    bool found = editor->findFirst(text, opts.regex, opts.caseSensitive, opts.wholeWord, false, true);
    while (found) {
        int lineFrom = 0, indexFrom = 0, lineTo = 0, indexTo = 0;
        editor->getSelection(&lineFrom, &indexFrom, &lineTo, &indexTo);
        auto *item = new QListWidgetItem(
            QStringLiteral("%1: %2").arg(lineFrom + 1).arg(editor->text(lineFrom).trimmed()));
        item->setData(Qt::UserRole, QPoint(lineFrom, indexFrom));
        results_->addItem(item);
        ++count;
        found = editor->findNext();
    }

    editor->setCursorPosition(origLine, origIndex);

    resultsDock_->setWindowTitle(tr("Search Results (%1)").arg(count));
    resultsDock_->show();
    resultsDock_->raise();
}

void MainWindow::onResultActivated(QListWidgetItem *item)
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    const QPoint p = item->data(Qt::UserRole).toPoint();
    editor->setCursorPosition(p.x(), p.y());
    editor->ensureLineVisible(p.x());
    editor->setFocus();
}

void MainWindow::onReplaceRequested(const QString &text, const QString &replacement, const SearchOptions &opts)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || text.isEmpty())
        return;
    if (editor->selectedText() == text)
        editor->replace(replacement);
    editor->findFirst(text, opts.regex, opts.caseSensitive, opts.wholeWord, opts.wrap, true);
}

void MainWindow::onReplaceAllRequested(const QString &text, const QString &replacement, const SearchOptions &opts)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || text.isEmpty())
        return;
    editor->setCursorPosition(0, 0);
    int count = 0;
    if (editor->findFirst(text, opts.regex, opts.caseSensitive, opts.wholeWord, false, true)) {
        do {
            editor->replace(replacement);
            ++count;
        } while (editor->findNext());
    }
    statusBar()->showMessage(tr("Replaced %1 occurrence(s)").arg(count), 4000);
}

void MainWindow::toggleDarkMode(bool enabled)
{
    dark_ = enabled;
    for (int i = 0; i < tabs_->count(); ++i) {
        if (auto *editor = qobject_cast<QsciScintilla *>(tabs_->widget(i)))
            applyTheme(editor);
    }
}

void MainWindow::updateStatus(int line, int index)
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    QString eol;
    switch (editor->eolMode()) {
    case QsciScintilla::EolWindows: eol = QStringLiteral("CRLF"); break;
    case QsciScintilla::EolMac: eol = QStringLiteral("CR"); break;
    default: eol = QStringLiteral("LF"); break;
    }
    const QString enc = states_[editor].encodingName.isEmpty() ? QStringLiteral("UTF-8") : states_[editor].encodingName;
    statusBar()->showMessage(QStringLiteral("Ln %1, Col %2   %3   %4")
                                 .arg(line + 1)
                                 .arg(index + 1)
                                 .arg(enc, eol));
}

void MainWindow::about()
{
    QMessageBox box(this);
    box.setWindowTitle(tr("About Notepad11"));
    box.setIconPixmap(QPixmap(QStringLiteral(":/logo/logo"))
                          .scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    box.setText(tr("<b>Notepad11</b><br>A Qt/QScintilla cross-platform text editor."));
    box.exec();
}

void MainWindow::checkForUpdates()
{
    if (updater_)
        updater_->checkForUpdates();
}

void MainWindow::onUpdateAvailable(const QString &version, const QString &url, const QString &notes)
{
    QMessageBox box(this);
    box.setWindowTitle(tr("Update Available"));
    box.setText(tr("<b>Notepad11</b> v%1 is available.").arg(version));
    if (!notes.isEmpty())
        box.setInformativeText(notes);
    QPushButton *download = box.addButton(tr("Download"), QMessageBox::AcceptRole);
    box.addButton(tr("Later"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() == download && !url.isEmpty())
        QDesktopServices::openUrl(QUrl(url));
}

void MainWindow::updateTitle()
{
    QsciScintilla *editor = currentEditor();
    QString path = tr("Untitled");
    if (editor && !states_[editor].filePath.isEmpty())
        path = states_[editor].filePath;
    if (editor && states_[editor].modified)
        path += QLatin1Char('*');
    setWindowTitle(QStringLiteral("%1 - Notepad11").arg(path));
}

void MainWindow::updateTabLabel(QsciScintilla *editor)
{
    const int index = tabs_->indexOf(editor);
    if (index < 0)
        return;
    QString name = states_[editor].filePath.isEmpty() ? tr("Untitled")
                                                     : QFileInfo(states_[editor].filePath).fileName();
    if (states_[editor].modified)
        name += QLatin1Char('*');
    tabs_->setTabText(index, name);
    tabs_->setTabToolTip(index, states_[editor].filePath);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    for (int i = 0; i < tabs_->count(); ++i) {
        QsciScintilla *editor = qobject_cast<QsciScintilla *>(tabs_->widget(i));
        if (editor && !maybeSaveEditor(editor)) {
            event->ignore();
            return;
        }
    }
    event->accept();
}
