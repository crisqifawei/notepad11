#include "MainWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QColor>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QStringConverter>
#include <QToolBar>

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

QsciScintilla::EolMode detectEol(const QByteArray &data)
{
    if (data.contains("\r\n"))
        return QsciScintilla::EolWindows;
    if (data.contains('\r'))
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
    setupEditor();
    createActions();
    createMenus();
    createToolBar();
    applyTheme();
    updateTitle();
    resize(1000, 720);
}

void MainWindow::setupEditor()
{
    editor_ = new QsciScintilla(this);
    setCentralWidget(editor_);

    editor_->setUtf8(true);
    editor_->setFont(QFont(QStringLiteral("Menlo"), 12));
    editor_->setTabWidth(4);
    editor_->setIndentationWidth(4);
    editor_->setIndentationsUseTabs(false);
    editor_->setAutoIndent(true);
    editor_->setBraceMatching(QsciScintilla::SloppyBraceMatch);
    editor_->setWrapMode(QsciScintilla::WrapNone);

    editor_->setMarginType(0, QsciScintilla::NumberMargin);
    editor_->setMarginWidth(0, QStringLiteral("00000"));
    editor_->setMarginLineNumbers(0, true);

    editor_->setFolding(QsciScintilla::BoxedTreeFoldStyle);
    editor_->setMarginSensitivity(2, true);

    editor_->setCaretLineVisible(true);

    connect(editor_, &QsciScintilla::textChanged, this, [this] {
        isModified_ = true;
        updateTitle();
    });
    connect(editor_, &QsciScintilla::cursorPositionChanged, this, &MainWindow::updateStatus);
}

void MainWindow::applyTheme()
{
    const QColor fg = dark_ ? QColor(QStringLiteral("#d4d4d4")) : QColor(QStringLiteral("#000000"));
    const QColor bg = dark_ ? QColor(QStringLiteral("#1e1e1e")) : QColor(QStringLiteral("#ffffff"));
    const QColor marginFg = dark_ ? QColor(QStringLiteral("#6e7681")) : QColor(QStringLiteral("#808080"));
    const QColor marginBg = dark_ ? QColor(QStringLiteral("#252526")) : QColor(QStringLiteral("#f7f7f7"));
    const QColor caretBg = dark_ ? QColor(QStringLiteral("#2a2d2e")) : QColor(QStringLiteral("#eef6ff"));

    editor_->setColor(fg);
    editor_->setPaper(bg);
    editor_->setMarginsForegroundColor(marginFg);
    editor_->setMarginsBackgroundColor(marginBg);
    editor_->setCaretLineBackgroundColor(caretBg);

    if (QsciLexer *lexer = editor_->lexer()) {
        lexer->setDefaultColor(fg);
        lexer->setDefaultPaper(bg);
    }
}

void MainWindow::createActions()
{
    newAct_ = new QAction(tr("&New"), this);
    newAct_->setShortcut(QKeySequence::New);
    connect(newAct_, &QAction::triggered, this, &MainWindow::newFile);

    openAct_ = new QAction(tr("&Open..."), this);
    openAct_->setShortcut(QKeySequence::Open);
    connect(openAct_, &QAction::triggered, this, &MainWindow::openFile);

    saveAct_ = new QAction(tr("&Save"), this);
    saveAct_->setShortcut(QKeySequence::Save);
    connect(saveAct_, &QAction::triggered, this, [this] { saveFile(); });

    saveAsAct_ = new QAction(tr("Save &As..."), this);
    saveAsAct_->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAct_, &QAction::triggered, this, [this] { saveFileAs(); });

    undoAct_ = new QAction(tr("&Undo"), this);
    undoAct_->setShortcut(QKeySequence::Undo);
    connect(undoAct_, &QAction::triggered, editor_, &QsciScintilla::undo);

    redoAct_ = new QAction(tr("&Redo"), this);
    redoAct_->setShortcut(QKeySequence::Redo);
    connect(redoAct_, &QAction::triggered, editor_, &QsciScintilla::redo);

    findAct_ = new QAction(tr("&Find..."), this);
    findAct_->setShortcut(QKeySequence::Find);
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
    fileMenu->addAction(tr("&Quit"), QKeySequence::Quit, this, &QWidget::close);

    QMenu *editMenu = menuBar()->addMenu(tr("&Edit"));
    editMenu->addAction(undoAct_);
    editMenu->addAction(redoAct_);
    editMenu->addSeparator();
    editMenu->addAction(tr("Cu&t"), QKeySequence::Cut, editor_, &QsciScintilla::cut);
    editMenu->addAction(tr("&Copy"), QKeySequence::Copy, editor_, &QsciScintilla::copy);
    editMenu->addAction(tr("&Paste"), QKeySequence::Paste, editor_, &QsciScintilla::paste);
    editMenu->addAction(tr("Select &All"), QKeySequence::SelectAll, editor_, &QsciScintilla::selectAll);
    editMenu->addSeparator();
    editMenu->addAction(findAct_);
    editMenu->addAction(replaceAct_);

    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));
    viewMenu->addAction(darkAct_);

    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(tr("&About Notepad11"), this, &MainWindow::about);
}

void MainWindow::createToolBar()
{
    QToolBar *toolbar = addToolBar(tr("Main"));
    toolbar->setMovable(false);
    toolbar->addAction(newAct_);
    toolbar->addAction(openAct_);
    toolbar->addAction(saveAct_);
    toolbar->addSeparator();
    toolbar->addAction(undoAct_);
    toolbar->addAction(redoAct_);
    toolbar->addSeparator();
    toolbar->addAction(findAct_);
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;
    editor_->clear();
    currentFile_.clear();
    encodingName_.clear();
    isModified_ = false;
    editor_->setLexer(nullptr);
    updateTitle();
}

void MainWindow::openFile()
{
    if (!maybeSave())
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Open File"), QString(),
        tr("All Files (*);;Text Files (*.txt *.md *.c *.cpp *.h *.py *.js *.json *.xml *.html *.css *.yml)"));
    if (path.isEmpty())
        return;
    if (!loadFile(path))
        return;
    currentFile_ = path;
    isModified_ = false;
    applyLexer(path);
    updateTitle();
}

bool MainWindow::saveFile()
{
    if (currentFile_.isEmpty())
        return saveFileAs();
    return writeFile(currentFile_);
}

bool MainWindow::saveFileAs()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Save As"), QString(), tr("All Files (*)"));
    if (path.isEmpty())
        return false;
    currentFile_ = path;
    applyLexer(path);
    return writeFile(path);
}

bool MainWindow::maybeSave()
{
    if (!isModified_)
        return true;
    const auto ret = QMessageBox::warning(
        this, tr("Notepad11"),
        tr("The document has been modified.\nDo you want to save your changes?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (ret == QMessageBox::Save)
        return saveFile();
    return ret == QMessageBox::Discard;
}

bool MainWindow::loadFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Notepad11"), tr("Cannot open file:\n%1").arg(path));
        return false;
    }

    QByteArray data = file.readAll();
    const QsciScintilla::EolMode eol = detectEol(data);
    editor_->setText(decodeText(data, &encodingName_));
    editor_->setEolMode(eol);
    editor_->setModified(false);
    return true;
}

bool MainWindow::writeFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("Notepad11"), tr("Cannot write file:\n%1").arg(path));
        return false;
    }
    file.write(editor_->text().toUtf8());
    file.close();
    editor_->setModified(false);
    isModified_ = false;
    updateTitle();
    statusBar()->showMessage(tr("Saved %1").arg(path), 3000);
    return true;
}

void MainWindow::applyLexer(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    QsciLexer *lexer = createLexerFor(suffix);
    editor_->setLexer(lexer);
    if (lexer) {
        lexer->setDefaultFont(editor_->font());
        applyTheme();
    }
}

void MainWindow::ensureFindDialog()
{
    if (findDlg_)
        return;
    findDlg_ = new FindReplaceDialog(this);
    connect(findDlg_, &FindReplaceDialog::findRequested, this, &MainWindow::onFindRequested);
    connect(findDlg_, &FindReplaceDialog::replaceRequested, this, &MainWindow::onReplaceRequested);
    connect(findDlg_, &FindReplaceDialog::replaceAllRequested, this, &MainWindow::onReplaceAllRequested);
}

void MainWindow::showFindDialog()
{
    ensureFindDialog();
    if (editor_->hasSelectedText())
        findDlg_->setFindText(editor_->selectedText());
    findDlg_->setFindOnly(true);
    findDlg_->show();
    findDlg_->raise();
    findDlg_->activateWindow();
}

void MainWindow::showReplaceDialog()
{
    ensureFindDialog();
    if (editor_->hasSelectedText())
        findDlg_->setFindText(editor_->selectedText());
    findDlg_->setFindOnly(false);
    findDlg_->show();
    findDlg_->raise();
    findDlg_->activateWindow();
}

void MainWindow::onFindRequested(const QString &text, const SearchOptions &opts)
{
    if (text.isEmpty())
        return;
    const bool found = editor_->findFirst(text, opts.regex, opts.caseSensitive, opts.wholeWord, opts.wrap, true);
    if (!found)
        statusBar()->showMessage(tr("Text not found"), 3000);
}

void MainWindow::onReplaceRequested(const QString &text, const QString &replacement, const SearchOptions &opts)
{
    if (text.isEmpty())
        return;
    if (editor_->selectedText() == text) {
        editor_->replace(replacement);
        editor_->findNext();
    } else if (editor_->findFirst(text, opts.regex, opts.caseSensitive, opts.wholeWord, opts.wrap, true)) {
        editor_->replace(replacement);
        editor_->findNext();
    }
}

void MainWindow::onReplaceAllRequested(const QString &text, const QString &replacement, const SearchOptions &opts)
{
    if (text.isEmpty())
        return;
    editor_->setCursorPosition(0, 0);
    int count = 0;
    if (editor_->findFirst(text, opts.regex, opts.caseSensitive, opts.wholeWord, false, true)) {
        do {
            editor_->replace(replacement);
            ++count;
        } while (editor_->findNext());
    }
    statusBar()->showMessage(tr("Replaced %1 occurrence(s)").arg(count), 4000);
}

void MainWindow::toggleDarkMode(bool enabled)
{
    dark_ = enabled;
    applyTheme();
}

void MainWindow::updateStatus(int line, int index)
{
    QString eol;
    switch (editor_->eolMode()) {
    case QsciScintilla::EolWindows: eol = QStringLiteral("CRLF"); break;
    case QsciScintilla::EolMac: eol = QStringLiteral("CR"); break;
    default: eol = QStringLiteral("LF"); break;
    }
    const QString enc = encodingName_.isEmpty() ? QStringLiteral("UTF-8") : encodingName_;
    statusBar()->showMessage(QStringLiteral("Ln %1, Col %2   %3   %4")
                                 .arg(line + 1)
                                 .arg(index + 1)
                                 .arg(enc, eol));
}

void MainWindow::about()
{
    QMessageBox::about(this, tr("About Notepad11"),
        tr("<b>Notepad11</b><br>A Qt/QScintilla cross-platform text editor."));
}

void MainWindow::updateTitle()
{
    QString title = currentFile_.isEmpty() ? tr("Untitled") : QFileInfo(currentFile_).fileName();
    if (isModified_)
        title += QLatin1Char('*');
    setWindowTitle(QStringLiteral("%1 - Notepad11").arg(title));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}
