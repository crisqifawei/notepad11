#include "MainWindow.h"

#include "TextOps.h"
#include "UpdateChecker.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QColor>
#include <QColorDialog>
#include <QDateTime>
#include <QDesktopServices>
#include <QDockWidget>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontDialog>
#include <QGuiApplication>
#include <QInputDialog>
#include <QLabel>
#include <QKeySequence>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMimeData>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QProxyStyle>
#include <QStyleOption>
#include <QPrintDialog>
#include <QRectF>
#include <QRegularExpression>
#include <QSettings>
#include <QScreen>
#include <QSvgRenderer>
#include <QStatusBar>
#include <QStyle>
#include <QStyleFactory>
#include <QPushButton>
#include <QTabWidget>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTranslator>
#include <QUrl>
#include <QUuid>

#include <Qsci/qsciscintilla.h>
#include <Qsci/qscilexer.h>
#include <Qsci/qscilexerasm.h>
#include <Qsci/qscilexeravs.h>
#include <Qsci/qscilexerbash.h>
#include <Qsci/qscilexerbatch.h>
#include <Qsci/qscilexercmake.h>
#include <Qsci/qscilexercoffeescript.h>
#include <Qsci/qscilexercpp.h>
#include <Qsci/qscilexercsharp.h>
#include <Qsci/qscilexercss.h>
#include <Qsci/qscilexerd.h>
#include <Qsci/qscilexerdiff.h>
#include <Qsci/qscilexeredifact.h>
#include <Qsci/qscilexerfortran.h>
#include <Qsci/qscilexerfortran77.h>
#include <Qsci/qscilexerhtml.h>
#include <Qsci/qscilexeridl.h>
#include <Qsci/qscilexerintelhex.h>
#include <Qsci/qscilexerjava.h>
#include <Qsci/qscilexerjavascript.h>
#include <Qsci/qscilexerjson.h>
#include <Qsci/qscilexerlua.h>
#include <Qsci/qscilexermakefile.h>
#include <Qsci/qscilexermarkdown.h>
#include <Qsci/qscilexermasm.h>
#include <Qsci/qscilexermatlab.h>
#include <Qsci/qscilexernasm.h>
#include <Qsci/qscilexeroctave.h>
#include <Qsci/qscilexerpascal.h>
#include <Qsci/qscilexerperl.h>
#include <Qsci/qscilexerpo.h>
#include <Qsci/qscilexerpostscript.h>
#include <Qsci/qscilexerpov.h>
#include <Qsci/qscilexerproperties.h>
#include <Qsci/qscilexerpython.h>
#include <Qsci/qscilexerruby.h>
#include <Qsci/qscilexerspice.h>
#include <Qsci/qscilexersql.h>
#include <Qsci/qscilexersrec.h>
#include <Qsci/qscilexertcl.h>
#include <Qsci/qscilexertekhex.h>
#include <Qsci/qscilexertex.h>
#include <Qsci/qscilexerverilog.h>
#include <Qsci/qscilexervhdl.h>
#include <Qsci/qscilexerxml.h>
#include <Qsci/qscilexeryaml.h>
#include <Qsci/qsciprinter.h>

namespace {

constexpr int kHighlightIndicator = 16;
constexpr int kBookmarkMarker = 1;

// Fusion 忽略 QToolBar stylesheet 的 background / ::separator，
// 用 QProxyStyle 绘制与原生 BTNS_SEP 一致的 1px 竖线。
class ToolbarStyle : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                       QPainter *painter, const QWidget *widget) const override
    {
        // 原生 BTNS_BUTTON 不画下拉箭头，保留 Qt 菜单弹出行为。
        if (element == PE_IndicatorArrowDown && widget && widget->parentWidget()
            && widget->parentWidget()->objectName() == QLatin1String("mainToolBar"))
            return;
        if (element == PE_IndicatorToolBarSeparator) {
            const QRect rect = option->rect.adjusted(0, 4, 0, -4);
            const int x = rect.left() + rect.width() / 2;
            painter->fillRect(QRect(x, rect.top(), 1, rect.height()),
                              QColor(QStringLiteral("#5b5b5b")));
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    void drawControl(ControlElement element, const QStyleOption *option,
                     QPainter *painter, const QWidget *widget) const override
    {
        if (element == CE_ToolBar && option) {
            QProxyStyle::drawControl(element, option, painter, widget);
            // 原生 rebar 暗色背景 rgbDarkBkgColorRef = #141414。
            painter->fillRect(option->rect, QColor(QStringLiteral("#141414")));
            return;
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }

    int pixelMetric(PixelMetric metric, const QStyleOption *option,
                    const QWidget *widget) const override
    {
        // 原生 TBSTYLE_EX_MIXEDBUTTONS 按钮内边距比 Fusion 默认更紧凑。
        if (metric == PM_ToolBarItemMargin || metric == PM_ToolBarItemSpacing)
            return 0;
        if (metric == PM_ToolBarFrameWidth)
            return 1;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption *option,
                           const QSize &contentsSize, const QWidget *widget) const override
    {
        QSize size = QProxyStyle::sizeFromContents(type, option, contentsSize, widget);
        if (type == CT_ToolButton) {
            // 原生 24px 图像列表的按钮节距约 32 物理像素，收紧约 4 物理像素。
            const qreal dpr = widget ? widget->devicePixelRatioF() : qApp->devicePixelRatio();
            size.rwidth() -= qMax(0, qRound(4.0 / dpr));
        }
        return size;
    }
};

// Qt 的 BMP 读取器忽略 32 位 BMP 的 alpha 通道（返回 Format_RGB32），
// 而原生 LoadImage(..., LR_CREATEDIBSECTION) 保留 alpha；
// cell 29/30/31 的白色方框正是靠 alpha=0 透明的，需直接解析 BGRA 像素。
// 实测 ImageList_AddMasked(..., CLR_DEFAULT) 不会遮掉任何 alpha>0 的像素，
// 图像 DIB 的 alpha 与原始 BGRA 逐像素一致（RGB 仅预乘），故无需再做黑色透明键。
QImage loadToolbarStrip(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QImage();
    const QByteArray data = file.readAll();
    if (data.size() < 54)
        return QImage();
    const uchar *bytes = reinterpret_cast<const uchar *>(data.constData());
    auto u16 = [&](int off) { return quint16(bytes[off]) | (quint16(bytes[off + 1]) << 8); };
    auto u32 = [&](int off) {
        return quint32(bytes[off]) | (quint32(bytes[off + 1]) << 8) |
               (quint32(bytes[off + 2]) << 16) | (quint32(bytes[off + 3]) << 24);
    };
    const int pixelOffset = static_cast<int>(u32(10));
    const int width = static_cast<qint32>(u32(18));
    const int height = qAbs(static_cast<qint32>(u32(22)));
    if (u16(28) != 32 || width <= 0 || height <= 0 ||
        pixelOffset + width * height * 4 > data.size())
        return QImage();

    QImage image(width, height, QImage::Format_ARGB32);
    for (int y = 0; y < height; ++y) {
        const int bmpY = height - 1 - y; // BMP 正高度为自下而上存储
        const uchar *row = bytes + pixelOffset + bmpY * width * 4;
        for (int x = 0; x < width; ++x) {
            const int o = x * 4;
            image.setPixel(x, y, qRgba(row[o + 2], row[o + 1], row[o], row[o + 3]));
        }
    }
    return image;
}

struct LexerDef
{
    const char *name;
    QsciLexer *(*make)();
    const char *suffixes;
    const char *lineComment;
    const char *blockOpen;
    const char *blockClose;
};

const QVector<LexerDef> &lexerDefs()
{
    static const QVector<LexerDef> defs = {
        { "C / C++",       [] { return static_cast<QsciLexer *>(new QsciLexerCPP); },          "c cc cpp cxx h hh hpp hxx", "// ", "/*", "*/" },
        { "C#",            [] { return static_cast<QsciLexer *>(new QsciLexerCSharp); },       "cs", "// ", "/*", "*/" },
        { "Java",          [] { return static_cast<QsciLexer *>(new QsciLexerJava); },         "java", "// ", "/*", "*/" },
        { "JavaScript",    [] { return static_cast<QsciLexer *>(new QsciLexerJavaScript); },   "js mjs ts", "// ", "/*", "*/" },
        { "Python",        [] { return static_cast<QsciLexer *>(new QsciLexerPython); },       "py pyw", "# ", "\"\"\"", "\"\"\"" },
        { "JSON",          [] { return static_cast<QsciLexer *>(new QsciLexerJSON); },         "json jsonc", "// ", "", "" },
        { "HTML",          [] { return static_cast<QsciLexer *>(new QsciLexerHTML); },         "html htm", "", "<!--", "-->" },
        { "XML",           [] { return static_cast<QsciLexer *>(new QsciLexerXML); },          "xml xaml resx plist", "", "<!--", "-->" },
        { "CSS",           [] { return static_cast<QsciLexer *>(new QsciLexerCSS); },          "css scss less", "// ", "/*", "*/" },
        { "SQL",           [] { return static_cast<QsciLexer *>(new QsciLexerSQL); },          "sql", "-- ", "/*", "*/" },
        { "Bash / Shell",  [] { return static_cast<QsciLexer *>(new QsciLexerBash); },         "sh bash zsh", "# ", "", "" },
        { "Batch",         [] { return static_cast<QsciLexer *>(new QsciLexerBatch); },        "bat cmd", "REM ", "", "" },
        { "Markdown",      [] { return static_cast<QsciLexer *>(new QsciLexerMarkdown); },     "md markdown", "", "<!--", "-->" },
        { "YAML",          [] { return static_cast<QsciLexer *>(new QsciLexerYAML); },         "yml yaml", "# ", "", "" },
        { "Ruby",          [] { return static_cast<QsciLexer *>(new QsciLexerRuby); },         "rb", "# ", "=begin", "=end" },
        { "Perl",          [] { return static_cast<QsciLexer *>(new QsciLexerPerl); },         "pl pm", "# ", "=pod", "=cut" },
        { "Lua",           [] { return static_cast<QsciLexer *>(new QsciLexerLua); },          "lua", "-- ", "--[[", "]]" },
        { "Properties",    [] { return static_cast<QsciLexer *>(new QsciLexerProperties); },   "ini cfg conf properties", "# ", "", "" },
        { "Diff / Patch",  [] { return static_cast<QsciLexer *>(new QsciLexerDiff); },         "diff patch", "", "", "" },
        { "Makefile",      [] { return static_cast<QsciLexer *>(new QsciLexerMakefile); },     "mk mak make", "# ", "", "" },
        { "CMake",         [] { return static_cast<QsciLexer *>(new QsciLexerCMake); },         "cmake", "# ", "", "" },
        { "Pascal",        [] { return static_cast<QsciLexer *>(new QsciLexerPascal); },       "pas pp dpr", "// ", "{", "}" },
        { "D",             [] { return static_cast<QsciLexer *>(new QsciLexerD); },            "d", "// ", "/*", "*/" },
        { "Fortran",       [] { return static_cast<QsciLexer *>(new QsciLexerFortran); },      "f90 f95 f03", "! ", "", "" },
        { "Fortran 77",    [] { return static_cast<QsciLexer *>(new QsciLexerFortran77); },    "f f77", "c ", "", "" },
        { "Verilog",       [] { return static_cast<QsciLexer *>(new QsciLexerVerilog); },      "v sv vh", "// ", "/*", "*/" },
        { "VHDL",          [] { return static_cast<QsciLexer *>(new QsciLexerVHDL); },         "vhd vhdl", "-- ", "", "" },
        { "NASM",          [] { return static_cast<QsciLexer *>(new QsciLexerNASM); },         "nasm", "; ", "", "" },
        { "MASM",          [] { return static_cast<QsciLexer *>(new QsciLexerMASM); },         "masm", "; ", "", "" },
        { "TeX",           [] { return static_cast<QsciLexer *>(new QsciLexerTeX); },          "tex latex", "% ", "", "" },
        { "Matlab",        [] { return static_cast<QsciLexer *>(new QsciLexerMatlab); },       "m", "% ", "%{", "%}" },
        { "Octave",        [] { return static_cast<QsciLexer *>(new QsciLexerOctave); },       "oct", "% ", "%{", "%}" },
        { "CoffeeScript",  [] { return static_cast<QsciLexer *>(new QsciLexerCoffeeScript); }, "coffee", "# ", "###", "###" },
        { "TCL",           [] { return static_cast<QsciLexer *>(new QsciLexerTCL); },          "tcl tk", "# ", "", "" },
        { "PostScript",    [] { return static_cast<QsciLexer *>(new QsciLexerPostScript); },   "ps eps", "% ", "", "" },
        { "PO",            [] { return static_cast<QsciLexer *>(new QsciLexerPO); },           "po pot", "# ", "", "" },
        { "POV-Ray",       [] { return static_cast<QsciLexer *>(new QsciLexerPOV); },          "pov ini", "// ", "/*", "*/" },
        { "IDL",           [] { return static_cast<QsciLexer *>(new QsciLexerIDL); },          "idl pro", "; ", "", "" },
        { "Spice",         [] { return static_cast<QsciLexer *>(new QsciLexerSpice); },        "sp cir", "* ", "", "" },
        { "EDIFACT",       [] { return static_cast<QsciLexer *>(new QsciLexerEDIFACT); },      "edi", "", "", "" },
        { "AVS",           [] { return static_cast<QsciLexer *>(new QsciLexerAVS); },          "avs", "# ", "", "" },
        { "Intel HEX",     [] { return static_cast<QsciLexer *>(new QsciLexerIntelHex); },     "hex", "", "", "" },
        { "Motorola SREC", [] { return static_cast<QsciLexer *>(new QsciLexerSRec); },         "srec s19", "", "", "" },
        { "Tektronix HEX", [] { return static_cast<QsciLexer *>(new QsciLexerTekHex); },       "tek", "", "", "" },
    };
    return defs;
}

const LexerDef *findLexerDef(const QString &name)
{
    for (const LexerDef &def : lexerDefs()) {
        if (name == QLatin1String(def.name))
            return &def;
    }
    return nullptr;
}

QString autoLexerNameForPath(const QString &path)
{
    const QFileInfo info(path);
    const QString base = info.fileName().toLower();
    if (base == QLatin1String("makefile") || base == QLatin1String("gnumakefile"))
        return QStringLiteral("Makefile");
    if (base == QLatin1String("cmakelists.txt"))
        return QStringLiteral("CMake");
    const QString suffix = info.suffix().toLower();
    for (const LexerDef &def : lexerDefs()) {
        const QStringList suffixes = QString::fromLatin1(def.suffixes).split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (suffixes.contains(suffix))
            return QLatin1String(def.name);
    }
    return QStringLiteral("Plain Text");
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setAcceptDrops(true);
    qApp->installEventFilter(this);

#if defined(Q_OS_WIN)
    font_ = QFont(QStringLiteral("Consolas"), 10);
#elif defined(Q_OS_MACOS)
    font_ = QFont(QStringLiteral("Menlo"), 12);
#else
    font_ = QFont(QStringLiteral("Monospace"), 10);
#endif
    defaultStyleName_ = qApp->style()->objectName();

    loadSettings();
    // 加载界面语言（默认中文），需在 createMenus 之前，让 tr() 直接用目标语言。
    setLanguage(QSettings(QStringLiteral("Notepad11"), QStringLiteral("Notepad11"))
                    .value(QStringLiteral("language"), QStringLiteral("zh_CN")).toString());
    setupUi();
    loadToolbarIcons();
    createMenus();
    createToolBar();
    createStatusBar();
    updateToolbarStates();
    applyAppTheme();
    applyEditorSettingsToAll();
    // 工具栏有 39 个位置，1280 的固定宽度在 1366 屏幕上会截掉右侧按钮。
    const QRect available = QGuiApplication::primaryScreen()->availableGeometry();
    resize(qMin(1280, available.width() - 80), qMin(820, available.height() - 80));

    updater_ = new UpdateChecker(this);
    connect(updater_, &UpdateChecker::updateAvailable, this, &MainWindow::onUpdateAvailable);
    // 不在启动时自动检查或提示下载更新，仅响应用户从菜单发起的检查。
}

void MainWindow::loadSettings()
{
    QSettings s(QStringLiteral("Notepad11"), QStringLiteral("Notepad11"));
    dark_ = s.value(QStringLiteral("dark"), true).toBool();
    alwaysOnTop_ = s.value(QStringLiteral("onTop"), false).toBool();
    toolbarVisible_ = s.value(QStringLiteral("toolbarVisible"), true).toBool();
    statusbarVisible_ = s.value(QStringLiteral("statusbarVisible"), true).toBool();

    settings_.wordWrap = s.value(QStringLiteral("wordWrap"), false).toBool();
    settings_.longLineMarker = s.value(QStringLiteral("longLineMarker"), false).toBool();
    settings_.longLineColumn = s.value(QStringLiteral("longLineColumn"), 80).toInt();
    settings_.indentGuides = s.value(QStringLiteral("indentGuides"), true).toBool();
    settings_.wrapSymbols = s.value(QStringLiteral("wrapSymbols"), false).toBool();
    settings_.showBlanks = s.value(QStringLiteral("showBlanks"), false).toBool();
    settings_.showEol = s.value(QStringLiteral("showEol"), false).toBool();
    settings_.braceMatching = s.value(QStringLiteral("braceMatching"), true).toBool();
    settings_.caretLine = s.value(QStringLiteral("caretLine"), true).toBool();
    settings_.lineNumbers = s.value(QStringLiteral("lineNumbers"), true).toBool();
    settings_.bookmarkMargin = s.value(QStringLiteral("bookmarkMargin"), true).toBool();
    settings_.folding = s.value(QStringLiteral("folding"), true).toBool();
    settings_.tabsAsSpaces = s.value(QStringLiteral("tabsAsSpaces"), true).toBool();
    settings_.tabWidth = s.value(QStringLiteral("tabWidth"), 4).toInt();
    settings_.autoIndent = s.value(QStringLiteral("autoIndent"), true).toBool();
    settings_.zoom = s.value(QStringLiteral("zoom"), 0).toInt();

    if (s.contains(QStringLiteral("font")))
        font_ = s.value(QStringLiteral("font")).value<QFont>();
    recentFiles_ = s.value(QStringLiteral("recentFiles")).toStringList();
    favorites_ = s.value(QStringLiteral("favorites")).toStringList();
}

void MainWindow::saveSettings() const
{
    QSettings s(QStringLiteral("Notepad11"), QStringLiteral("Notepad11"));
    s.setValue(QStringLiteral("geometry"), saveGeometry());
    s.setValue(QStringLiteral("dark"), dark_);
    s.setValue(QStringLiteral("onTop"), alwaysOnTop_);
    s.setValue(QStringLiteral("toolbarVisible"), toolbarVisible_);
    s.setValue(QStringLiteral("statusbarVisible"), statusbarVisible_);
    s.setValue(QStringLiteral("wordWrap"), settings_.wordWrap);
    s.setValue(QStringLiteral("longLineMarker"), settings_.longLineMarker);
    s.setValue(QStringLiteral("longLineColumn"), settings_.longLineColumn);
    s.setValue(QStringLiteral("indentGuides"), settings_.indentGuides);
    s.setValue(QStringLiteral("wrapSymbols"), settings_.wrapSymbols);
    s.setValue(QStringLiteral("showBlanks"), settings_.showBlanks);
    s.setValue(QStringLiteral("showEol"), settings_.showEol);
    s.setValue(QStringLiteral("braceMatching"), settings_.braceMatching);
    s.setValue(QStringLiteral("caretLine"), settings_.caretLine);
    s.setValue(QStringLiteral("lineNumbers"), settings_.lineNumbers);
    s.setValue(QStringLiteral("bookmarkMargin"), settings_.bookmarkMargin);
    s.setValue(QStringLiteral("folding"), settings_.folding);
    s.setValue(QStringLiteral("tabsAsSpaces"), settings_.tabsAsSpaces);
    s.setValue(QStringLiteral("tabWidth"), settings_.tabWidth);
    s.setValue(QStringLiteral("autoIndent"), settings_.autoIndent);
    s.setValue(QStringLiteral("zoom"), settings_.zoom);
    s.setValue(QStringLiteral("font"), font_);
    s.setValue(QStringLiteral("recentFiles"), recentFiles_);
    s.setValue(QStringLiteral("favorites"), favorites_);
}

void MainWindow::setupUi()
{
    tabs_ = new QTabWidget(this);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    tabs_->setDocumentMode(true);
    setCentralWidget(tabs_);

    connect(tabs_, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);
    connect(tabs_, &QTabWidget::currentChanged, this, [this] { refreshStatus(); updateTitle(); });

    results_ = new QListWidget(this);
    resultsDock_ = new QDockWidget(tr("Search Results"), this);
    resultsDock_->setObjectName(QStringLiteral("searchResultsDock"));
    resultsDock_->setWidget(results_);
    resultsDock_->setAllowedAreas(Qt::BottomDockWidgetArea);
    addDockWidget(Qt::BottomDockWidgetArea, resultsDock_);
    resultsDock_->hide();
    connect(results_, &QListWidget::itemClicked, this, &MainWindow::onResultActivated);

    statusTimer_ = new QTimer(this);
    statusTimer_->setSingleShot(true);
    statusTimer_->setInterval(80);
    connect(statusTimer_, &QTimer::timeout, this, &MainWindow::refreshStatus);

    const QSettings s(QStringLiteral("Notepad11"), QStringLiteral("Notepad11"));
    if (s.contains(QStringLiteral("geometry")))
        restoreGeometry(s.value(QStringLiteral("geometry")).toByteArray());

    newFile();
}

QsciScintilla *MainWindow::currentEditor() const
{
    return qobject_cast<QsciScintilla *>(tabs_->currentWidget());
}

QsciScintilla *MainWindow::createEditor()
{
    auto *editor = new QsciScintilla;

    editor->setUtf8(true);
    editor->setProperty("lexerName", QStringLiteral("Plain Text"));
    editor->setMarginType(0, QsciScintilla::NumberMargin);
    editor->setMarginType(1, QsciScintilla::SymbolMargin);
    editor->setMarginSensitivity(1, true);

    editor->markerDefine(QsciScintilla::Bookmark, kBookmarkMarker);
    editor->setMarginMarkerMask(1, 1 << kBookmarkMarker);
    connect(editor, &QsciScintilla::marginClicked, this, [this, editor](int margin, int line, Qt::KeyboardModifiers) {
        if (margin == 1)
            toggleBookmark();
        Q_UNUSED(editor);
        Q_UNUSED(line);
    });

    connect(editor, &QsciScintilla::modificationChanged, this, [this, editor](bool m) {
        states_[editor].modified = m;
        updateTabLabel(editor);
        updateTitle();
        scheduleStatus();
    });
    connect(editor, &QsciScintilla::cursorPositionChanged, this, [this] { scheduleStatus(); });
    connect(editor, &QsciScintilla::textChanged, this, [this] { scheduleStatus(); });
    connect(editor, &QsciScintilla::linesChanged, this, [this, editor] { updateLineNumberWidth(editor); });

    setupContextMenu(editor);
    return editor;
}

void MainWindow::newFile()
{
    QsciScintilla *editor = createEditor();
    TabState state;
    state.encodingName = TextOps::kUtf8;
    states_.insert(editor, state);
    applyLexer(editor);
    applyTheme(editor);
    applyEditorSettings(editor);
    tabs_->addTab(editor, tr("Untitled"));
    tabs_->setCurrentWidget(editor);
    updateTitle();
    refreshStatus();
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    makeAction(fileMenu, tr("&New"), QKeySequence::New, [this] { newFile(); }, 0);
    makeAction(fileMenu, tr("New &Window"), QKeySequence(Qt::ALT | Qt::Key_N), [this] { newFile(); }, 31);
    makeAction(fileMenu, tr("&Open..."), QKeySequence::Open, [this] { openFile(); }, 1);
    makeAction(fileMenu, tr("&Save"), QKeySequence::Save, [this] { saveFile(); }, 3);
    makeAction(fileMenu, tr("Save &As..."), QKeySequence::SaveAs, [this] { saveFileAs(); }, 17);
    makeAction(fileMenu, tr("Save &Copy..."), QKeySequence(Qt::CTRL | Qt::Key_F6), [this] { saveCopy(); }, 18);
    fileMenu->addSeparator();
    makeAction(fileMenu, tr("&Reload from Disk"), QKeySequence(Qt::Key_F5), [this] { revertFile(); });
    fileMenu->addSeparator();

    QMenu *pathMenu = fileMenu->addMenu(tr("Path to &Clipboard"));
    makeAction(pathMenu, tr("Copy &Filename Only"), QKeySequence(Qt::CTRL | Qt::Key_F9), [this] { copyPathToClipboard(0); });
    makeAction(pathMenu, tr("Copy &Directory Path Only"), QKeySequence(), [this] { copyPathToClipboard(1); });
    makeAction(pathMenu, tr("Copy &Full Path"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F9), [this] { copyPathToClipboard(2); });

    makeAction(fileMenu, tr("&Browse Folder..."), QKeySequence(Qt::CTRL | Qt::Key_M), [this] { openContainingFolder(); }, 2);
    makeAction(fileMenu, tr("&Launch Document"), QKeySequence(Qt::CTRL | Qt::Key_L), [this] { executeDocument(); }, 24);
    fileMenu->addSeparator();

    recentMenu_ = fileMenu->addMenu(tr("Recent (&History)"));
    connect(recentMenu_, &QMenu::aboutToShow, this, &MainWindow::rebuildRecentMenu);
    toolbarActions_.insert(27, recentMenu_->menuAction());
    recentMenu_->menuAction()->setIcon(toolbarIcons_.value(27));

    favoritesMenu_ = fileMenu->addMenu(tr("&Favorites"));
    connect(favoritesMenu_, &QMenu::aboutToShow, this, &MainWindow::rebuildFavoritesMenu);
    toolbarActions_.insert(21, favoritesMenu_->menuAction());
    favoritesMenu_->menuAction()->setIcon(toolbarIcons_.value(21));
    makeAction(favoritesMenu_, tr("&Add Current File"), QKeySequence(Qt::ALT | Qt::Key_K), [this] {
        QsciScintilla *editor = currentEditor();
        if (editor && !states_[editor].filePath.isEmpty()) {
            if (!favorites_.contains(states_[editor].filePath))
                favorites_.append(states_[editor].filePath);
            saveSettings();
            statusBar()->showMessage(tr("Added to favorites"), 3000);
        }
    }, 22);
    favoritesMenu_->addSeparator();

    fileMenu->addSeparator();
    makeAction(fileMenu, tr("&Print..."), QKeySequence::Print, [this] { printFile(); }, 20);
    fileMenu->addSeparator();
    makeAction(fileMenu, tr("E&xit"), QKeySequence(Qt::ALT | Qt::Key_F4), [this] { close(); }, 16);

    QMenu *editMenu = menuBar()->addMenu(tr("&Edit"));
    makeAction(editMenu, tr("&Undo"), QKeySequence::Undo, [this] {
        if (currentEditor()) currentEditor()->undo();
    }, 4);
    makeAction(editMenu, tr("&Redo"), QKeySequence::Redo, [this] {
        if (currentEditor()) currentEditor()->redo();
    }, 5);
    editMenu->addSeparator();
    makeAction(editMenu, tr("Cu&t"), QKeySequence::Cut, [this] {
        if (currentEditor()) currentEditor()->cut();
    }, 6);
    makeAction(editMenu, tr("&Copy"), QKeySequence::Copy, [this] {
        if (currentEditor()) currentEditor()->copy();
    }, 7);
    makeAction(editMenu, tr("&Paste"), QKeySequence::Paste, [this] {
        if (currentEditor()) currentEditor()->paste();
    }, 8);
    makeAction(editMenu, tr("&Delete"), QKeySequence::Delete, [this] {
        if (QsciScintilla *e = currentEditor())
            e->SendScintilla(QsciScintillaBase::SCI_CLEAR);
    });
    makeAction(editMenu, tr("Select &All"), QKeySequence::SelectAll, [this] {
        if (currentEditor()) currentEditor()->selectAll();
    });
    editMenu->addSeparator();

    QMenu *linesMenu = editMenu->addMenu(tr("&Lines"));
    makeAction(linesMenu, tr("Move &Up"), QKeySequence(Qt::ALT | Qt::Key_Up), [this] {
        if (currentEditor()) currentEditor()->SendScintilla(QsciScintillaBase::SCI_MOVESELECTEDLINESUP);
    });
    makeAction(linesMenu, tr("Move &Down"), QKeySequence(Qt::ALT | Qt::Key_Down), [this] {
        if (currentEditor()) currentEditor()->SendScintilla(QsciScintillaBase::SCI_MOVESELECTEDLINESDOWN);
    });
    makeAction(linesMenu, tr("&Transpose Lines"), QKeySequence(Qt::ALT | Qt::Key_D), [this] {
        if (currentEditor()) currentEditor()->SendScintilla(QsciScintillaBase::SCI_LINETRANSPOSE);
    });
    makeAction(linesMenu, tr("&Duplicate Line/Selection"), QKeySequence(Qt::CTRL | Qt::Key_D), [this] {
        if (currentEditor()) currentEditor()->SendScintilla(QsciScintillaBase::SCI_SELECTIONDUPLICATE);
    });
    makeAction(linesMenu, tr("&Delete Line"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D), [this] {
        if (currentEditor()) currentEditor()->SendScintilla(QsciScintillaBase::SCI_LINEDELETE);
    });
    linesMenu->addSeparator();
    makeAction(linesMenu, tr("&Join Lines"), QKeySequence(Qt::CTRL | Qt::Key_J), [this] {
        if (currentEditor()) currentEditor()->SendScintilla(QsciScintillaBase::SCI_LINESJOIN);
    });
    makeAction(linesMenu, tr("&Indent"), QKeySequence(Qt::Key_Tab), [this] {
        if (currentEditor()) currentEditor()->SendScintilla(QsciScintillaBase::SCI_TAB);
    });
    makeAction(linesMenu, tr("&Unindent"), QKeySequence(Qt::SHIFT | Qt::Key_Tab), [this] {
        if (currentEditor()) currentEditor()->SendScintilla(QsciScintillaBase::SCI_BACKTAB);
    });
    linesMenu->addSeparator();
    makeAction(linesMenu, tr("&Sort Lines A-Z"), QKeySequence(), [this] {
        transformLines([](const QString &text, const QString &eol) { return TextOps::sortLines(text, eol, false); });
    });
    makeAction(linesMenu, tr("Sort Lines &Z-A"), QKeySequence(), [this] {
        transformLines([](const QString &text, const QString &eol) { return TextOps::sortLines(text, eol, true); });
    });
    makeAction(linesMenu, tr("&Remove Duplicate Lines"), QKeySequence(), [this] {
        transformLines([](const QString &text, const QString &eol) { return TextOps::removeDuplicateLines(text, eol); });
    });
    makeAction(linesMenu, tr("Remove &Empty / Blank Lines"), QKeySequence(), [this] {
        transformLines([](const QString &text, const QString &eol) { return TextOps::removeEmptyLines(text, eol); });
    });
    makeAction(linesMenu, tr("Strip &Trailing Blanks"), QKeySequence(Qt::ALT | Qt::Key_W), [this] {
        transformLines([](const QString &text, const QString &eol) { return TextOps::trimTrailingBlanks(text, eol); });
    });

    editMenu->addSeparator();
    makeAction(editMenu, tr("&Toggle Line Comment"), QKeySequence(Qt::CTRL | Qt::Key_Q), [this] {
        transformLines([this](const QString &text, const QString &eol) {
            return TextOps::toggleLineComment(text, eol, lineCommentPrefix(currentEditor()));
        }, false);
    });
    makeAction(editMenu, tr("&Stream Comment"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Q), [this] { toggleStreamComment(); });
    makeAction(editMenu, tr("Select &Matching Brace"), QKeySequence(Qt::CTRL | Qt::Key_B), [this] {
        QsciScintilla *e = currentEditor();
        if (e) e->selectToMatchingBrace();
    });

    QMenu *bookmarks = editMenu->addMenu(tr("&Bookmarks"));
    makeAction(bookmarks, tr("&Toggle"), QKeySequence(Qt::CTRL | Qt::Key_F2), [this] { toggleBookmark(); });
    makeAction(bookmarks, tr("Goto &Next"), QKeySequence(Qt::Key_F2), [this] { gotoBookmark(true); });
    makeAction(bookmarks, tr("Goto &Previous"), QKeySequence(Qt::SHIFT | Qt::Key_F2), [this] { gotoBookmark(false); });
    makeAction(bookmarks, tr("&Clear All"), QKeySequence(Qt::ALT | Qt::Key_F2), [this] {
        if (currentEditor()) currentEditor()->markerDeleteAll(kBookmarkMarker);
    });

    QMenu *searchMenu = menuBar()->addMenu(tr("&Search"));
    makeAction(searchMenu, tr("&Find..."), QKeySequence::Find, [this] { showFindDialog(); }, 9);
    makeAction(searchMenu, tr("Find &Next"), QKeySequence(Qt::Key_F3), [this] { findNext(); });
    makeAction(searchMenu, tr("Find &Previous"), QKeySequence(Qt::SHIFT | Qt::Key_F3), [this] { findPrevious(); });
    makeAction(searchMenu, tr("Find Next &Selected"), QKeySequence(Qt::CTRL | Qt::Key_F3), [this] { findSelected(true); });
    makeAction(searchMenu, tr("Find Previous Selected"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F3), [this] { findSelected(false); });
    makeAction(searchMenu, tr("&Replace..."), QKeySequence(Qt::CTRL | Qt::Key_H), [this] { showReplaceDialog(); }, 10);
    makeAction(searchMenu, tr("Replace &Next"), QKeySequence(Qt::Key_F4), [this] { replaceNext(); });
    makeAction(searchMenu, tr("&Goto Line..."), QKeySequence(Qt::CTRL | Qt::Key_G), [this] { gotoLine(); });
    makeAction(searchMenu, tr("Find &All"), QKeySequence(), [this] {
        if (currentEditor() && !lastFindText_.isEmpty())
            onFindAllRequested(lastFindText_, lastFindOpts_);
        else
            showFindDialog();
    });
    makeAction(searchMenu, tr("Search in &Files..."), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), [this] {
        showFindDialog();
        statusBar()->showMessage(tr("Use Find All to list every match in this document"), 4000);
    }, 29);

    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));
    makeToggle(viewMenu, tr("&Word Wrap"), QKeySequence(Qt::CTRL | Qt::Key_W), &settings_.wordWrap, 11);
    makeToggle(viewMenu, tr("&Long Line Marker"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_L), &settings_.longLineMarker);
    makeToggle(viewMenu, tr("&Indentation Guides"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_G), &settings_.indentGuides);
    viewMenu->addSeparator();
    makeToggle(viewMenu, tr("Show &Wrap Symbols"), QKeySequence(), &settings_.wrapSymbols);
    makeToggle(viewMenu, tr("Show &Blanks"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_8), &settings_.showBlanks);
    makeToggle(viewMenu, tr("Show Line &Endings"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_9), &settings_.showEol);
    viewMenu->addSeparator();
    makeToggle(viewMenu, tr("&Line Numbers"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N), &settings_.lineNumbers);
    makeToggle(viewMenu, tr("&Bookmark Margin"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_M), &settings_.bookmarkMargin);
    makeToggle(viewMenu, tr("&Code Folding"), QKeySequence(), &settings_.folding);
    makeAction(viewMenu, tr("&Toggle Current Fold"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_F), [this] {
        if (QsciScintilla *e = currentEditor()) {
            int line = 0, index = 0;
            e->getCursorPosition(&line, &index);
            e->SendScintilla(QsciScintillaBase::SCI_TOGGLEFOLD, line);
        }
    }, 23);
    viewMenu->addSeparator();

    QMenu *zoomMenu = viewMenu->addMenu(tr("&Zoom"));
    makeAction(zoomMenu, tr("Zoom &In"), QKeySequence::ZoomIn, [this] {
        settings_.zoom = qMin(settings_.zoom + 2, 20);
        applyEditorSettingsToAll(); saveSettings();
    }, 12);
    makeAction(zoomMenu, tr("&Reset Zoom"), QKeySequence(Qt::CTRL | Qt::Key_0), [this] {
        settings_.zoom = 0;
        applyEditorSettingsToAll(); saveSettings();
    }, 30);
    makeAction(zoomMenu, tr("Zoom &Out"), QKeySequence::ZoomOut, [this] {
        settings_.zoom = qMax(settings_.zoom - 2, -10);
        applyEditorSettingsToAll(); saveSettings();
    }, 13);

    QAction *focusAct = viewMenu->addAction(tr("Focused &View (Full Screen)"), this, [this] {
        if (isFullScreen())
            showNormal();
        else
            showFullScreen();
    });
    focusAct->setShortcut(QKeySequence(Qt::Key_F11));
    focusAct->setIcon(toolbarIcons_.value(25));
    toolbarActions_.insert(25, focusAct);

    toolbarAct_ = makeToggle(viewMenu, tr("Show &Toolbar"), QKeySequence(), &toolbarVisible_);
    statusbarAct_ = makeToggle(viewMenu, tr("Show &Statusbar"), QKeySequence(), &statusbarVisible_);

    QMenu *formatMenu = menuBar()->addMenu(tr("&Format"));
    makeAction(formatMenu, tr("&Uppercase"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_U), [this] {
        transformSelection([](const QString &s) { return TextOps::toUpper(s); });
    });
    makeAction(formatMenu, tr("&Lowercase"), QKeySequence(Qt::CTRL | Qt::Key_U), [this] {
        transformSelection([](const QString &s) { return TextOps::toLower(s); });
    });
    makeAction(formatMenu, tr("&Invert Case"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_U), [this] {
        transformSelection([](const QString &s) { return TextOps::invertCase(s); });
    });
    makeAction(formatMenu, tr("&Title Case"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_I), [this] {
        transformSelection([](const QString &s) { return TextOps::titleCase(s); });
    });
    makeAction(formatMenu, tr("&Sentence Case"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_O), [this] {
        transformSelection([](const QString &s) { return TextOps::sentenceCase(s); });
    });
    formatMenu->addSeparator();
    makeAction(formatMenu, tr("&Tabify Indent"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_T), [this] {
        transformLines([this](const QString &t, const QString &e) { return TextOps::tabifyIndent(t, e, settings_.tabWidth); }, false);
    });
    makeAction(formatMenu, tr("&Untabify Selection"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), [this] {
        transformLines([this](const QString &t, const QString &e) { return TextOps::untabify(t, e, settings_.tabWidth); }, false);
    });
    formatMenu->addSeparator();
    makeAction(formatMenu, tr("&Base64 Encode"), QKeySequence(), [this] {
        transformSelection([](const QString &s) { return TextOps::base64Encode(s); });
    });
    makeAction(formatMenu, tr("Base64 &Decode"), QKeySequence(), [this] {
        transformSelection([this](const QString &s) {
            QString out;
            if (!TextOps::base64Decode(s, &out))
                statusBar()->showMessage(tr("Invalid Base64 input"), 3000);
            return out;
        });
    });
    makeAction(formatMenu, tr("&URL Encode"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_E), [this] {
        transformSelection([](const QString &s) { return TextOps::urlEncode(s); });
    });
    makeAction(formatMenu, tr("URL &Decode"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R), [this] {
        transformSelection([](const QString &s) { return TextOps::urlDecode(s); });
    });
    formatMenu->addSeparator();
    makeAction(formatMenu, tr("Invert &Backslashes"), QKeySequence(), [this] {
        transformSelection([](const QString &s) { return QString(s).replace(QLatin1Char('\\'), QLatin1Char('/')); });
    });
    makeAction(formatMenu, tr("Invert &Slashes"), QKeySequence(), [this] {
        transformSelection([](const QString &s) { return QString(s).replace(QLatin1Char('/'), QLatin1Char('\\')); });
    });

    QMenu *encodingMenu = menuBar()->addMenu(tr("&Encoding"));
    reloadEncodingMenu_ = encodingMenu->addMenu(tr("&Reopen As"));
    setEncodingMenu_ = encodingMenu->addMenu(tr("&Set Document As"));
    connect(reloadEncodingMenu_, &QMenu::aboutToShow, this, &MainWindow::rebuildEncodingMenus);
    connect(setEncodingMenu_, &QMenu::aboutToShow, this, &MainWindow::rebuildEncodingMenus);
    eolMenu_ = encodingMenu->addMenu(tr("Line &Endings"));
    QActionGroup *eolGroup = new QActionGroup(eolMenu_);
    eolGroup->setExclusive(true);
    const struct { const char *label; int mode; } eols[] = {
        { "Windows (CRLF)", QsciScintilla::EolWindows },
        { "Linux (LF)", QsciScintilla::EolUnix },
        { "Mac (CR)", QsciScintilla::EolMac },
    };
    for (const auto &eol : eols) {
        QAction *a = eolMenu_->addAction(tr(eol.label));
        a->setCheckable(true);
        a->setActionGroup(eolGroup);
        a->setData(eol.mode);
        connect(a, &QAction::triggered, this, [this, a] { setEolMode(a->data().toInt()); });
    }
    connect(eolMenu_, &QMenu::aboutToShow, this, [this, eolGroup] {
        QsciScintilla *e = currentEditor();
        if (!e)
            return;
        for (QAction *a : eolGroup->actions())
            a->setChecked(a->data().toInt() == static_cast<int>(e->eolMode()));
    });
    encodingMenu->addSeparator();
    makeAction(encodingMenu, tr("&Reload from Disk"), QKeySequence(Qt::Key_F5), [this] { revertFile(); });

    syntaxMenu_ = menuBar()->addMenu(tr("&Syntax"));
    connect(syntaxMenu_, &QMenu::aboutToShow, this, &MainWindow::rebuildSyntaxMenu);
    // 菜单栏标题只显示文字；工具栏按钮在 createToolBar() 中单独创建。
    syntaxMenu_->menuAction()->setIcon(QIcon());

    QMenu *toolsMenu = menuBar()->addMenu(tr("&Special Tools"));
    makeAction(toolsMenu, tr("&Open Containing Folder"), QKeySequence(), [this] { openContainingFolder(); });
    makeAction(toolsMenu, tr("&Launch Document"), QKeySequence(Qt::CTRL | Qt::Key_L), [this] { executeDocument(); });
    toolsMenu->addSeparator();
    makeAction(toolsMenu, tr("Insert Date/Time (&Short)"), QKeySequence(Qt::CTRL | Qt::Key_F5), [this] {
        insertText(QDateTime::currentDateTime().toString(Qt::TextDate));
    });
    makeAction(toolsMenu, tr("Insert Date/Time (&Long)"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F5), [this] {
        insertText(QDateTime::currentDateTime().toString(Qt::RFC2822Date));
    });
    makeAction(toolsMenu, tr("Insert &Timestamp"), QKeySequence(), [this] {
        insertText(QString::number(QDateTime::currentSecsSinceEpoch()));
    });
    makeAction(toolsMenu, tr("Copy &GUID to Clipboard"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Period), [this] {
        QApplication::clipboard()->setText(QUuid::createUuid().toString(QUuid::WithBraces).toUpper());
    });
    toolsMenu->addSeparator();
    makeAction(toolsMenu, tr("&Document Statistics..."), QKeySequence(), [this] { showDocumentStatistics(); });
    darkAct_ = makeToggle(toolsMenu, tr("&Dark Mode"), QKeySequence(), &dark_);
    connect(darkAct_, &QAction::toggled, this, [this](bool on) {
        dark_ = on;
        loadToolbarIcons();
        for (auto it = toolbarActions_.constBegin(); it != toolbarActions_.constEnd(); ++it)
            it.value()->setIcon(toolbarIcons_.value(it.key()));
        syntaxMenu_->menuAction()->setIcon(QIcon());
        if (syntaxToolButton_)
            syntaxToolButton_->setIcon(toolbarIcons_.value(14));
        applyAppTheme();
        applyEditorSettingsToAll();
        saveSettings();
    });
    onTopAct_ = makeToggle(toolsMenu, tr("Always on &Top"), QKeySequence(Qt::ALT | Qt::Key_T), &alwaysOnTop_, 28);
    connect(onTopAct_, &QAction::toggled, this, [this](bool on) {
        setWindowFlag(Qt::WindowStaysOnTopHint, on);
        show();
        saveSettings();
    });
    toolsMenu->addSeparator();
    makeAction(toolsMenu, tr("Check Website for &Update"), QKeySequence(), [this] { checkForUpdates(); });

    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    makeAction(helpMenu, tr("&About..."), QKeySequence(Qt::SHIFT | Qt::Key_F1), [this] { about(); });

    // 语言切换（中文 / English）
    QMenu *languageMenu = menuBar()->addMenu(tr("&Language"));
    QActionGroup *langGroup = new QActionGroup(this);
    langGroup->setExclusive(true);
    const QString currentLang = translator_ ? QStringLiteral("zh_CN") : QStringLiteral("en");
    const struct { QString id; QString label; } langs[] = {
        { QStringLiteral("zh_CN"), QStringLiteral("中文") },
        { QStringLiteral("en"), QStringLiteral("English") },
    };
    for (const auto &l : langs) {
        QAction *a = languageMenu->addAction(l.label);
        a->setCheckable(true);
        a->setActionGroup(langGroup);
        a->setChecked(l.id == currentLang);
        connect(a, &QAction::triggered, this, [this, l] { setLanguage(l.id); });
    }
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        retranslateUi();
}

void MainWindow::retranslateUi()
{
    // 构造函数早期（UI 尚未构建完）触发的 LanguageChange 直接忽略。
    if (!toolbar_ || !tabs_)
        return;

    // 1. 移除旧工具栏（其 action 随后随菜单一起删除）
    removeToolBar(toolbar_);
    delete toolbar_;
    toolbar_ = nullptr;
    // 2. 清空菜单（删除旧 action），重建以重新填充 toolbarActions_
    menuBar()->clear();
    createMenus();
    // 3. 重建工具栏、更新搜索结果面板标题
    createToolBar();
    if (resultsDock_)
        resultsDock_->setWindowTitle(tr("Search Results"));
    // 4. 刷新标题、标签页与状态栏
    updateTitle();
    refreshStatus();
}

void MainWindow::setLanguage(const QString &lang)
{
    if (translator_) {
        qApp->removeTranslator(translator_);
        delete translator_;
        translator_ = nullptr;
    }
    auto *t = new QTranslator(this);
    if (lang == QStringLiteral("zh_CN") && t->load(QStringLiteral(":/i18n/Notepad11_zh_CN"))) {
        qApp->installTranslator(t);
        translator_ = t;
    } else {
        delete t;
    }
    QSettings s(QStringLiteral("Notepad11"), QStringLiteral("Notepad11"));
    s.setValue(QStringLiteral("language"), lang);
}

QAction *MainWindow::makeAction(QMenu *menu, const QString &text, const QKeySequence &shortcut,
                                const std::function<void()> &fn, int iconIndex)
{
    QAction *action = menu->addAction(text, this, fn);
    if (!shortcut.isEmpty())
        action->setShortcut(shortcut);
    if (iconIndex >= 0) {
        action->setIcon(toolbarIcons_.value(iconIndex));
        toolbarActions_.insert(iconIndex, action);
    }
    return action;
}

QAction *MainWindow::makeToggle(QMenu *menu, const QString &text, const QKeySequence &shortcut,
                                bool *setting, int iconIndex)
{
    QAction *action = menu->addAction(text);
    action->setCheckable(true);
    action->setChecked(*setting);
    if (!shortcut.isEmpty())
        action->setShortcut(shortcut);
    if (iconIndex >= 0) {
        action->setIcon(toolbarIcons_.value(iconIndex));
        toolbarActions_.insert(iconIndex, action);
    }
    connect(action, &QAction::toggled, this, [this, setting](bool on) {
        *setting = on;
        applyEditorSettingsToAll();
        saveSettings();
    });
    return action;
}

void MainWindow::createToolBar()
{
    toolbar_ = addToolBar(tr("Main"));
    toolbar_->setMovable(false);
    toolbar_->setObjectName(QStringLiteral("mainToolBar"));
    toolbar_->setIconSize(QSize(toolbarIconSize(), toolbarIconSize()));
    toolbar_->setVisible(toolbarVisible_);

    // 与原生版 s_tbbMainWnd 前 39 项一致 (src/Notepad11.c:243，
    // 已用 TB_GETBUTTON 对 Bin\Release_x64_v143\Notepad11.exe 逐项核实)。
    static const int buttons[] = {
        0, 31, -1, 1, 3, 2, 27, -1, 4, 5, -1, 6, 7, 8, -1, 9, 10, -1,
        29, -1, 11, -1, 23, 25, -1, 21, 22, -1, 12, 30, 13, -1, 14, -1,
        24, -1, 28, -1, 16,
    };
    for (int index : buttons) {
        if (index < 0) {
            toolbar_->addSeparator();
            continue;
        }
        if (index == 14) {
            syntaxToolButton_ = new QToolButton(toolbar_);
            syntaxToolButton_->setAutoRaise(true);
            syntaxToolButton_->setIcon(toolbarIcons_.value(14));
            syntaxToolButton_->setToolTip(tr("&Syntax"));
            syntaxToolButton_->setMenu(syntaxMenu_);
            syntaxToolButton_->setPopupMode(QToolButton::InstantPopup);
            toolbar_->addWidget(syntaxToolButton_);
            continue;
        }
        if (QAction *action = toolbarActions_.value(index)) {
            toolbar_->addAction(action);
            if (QToolButton *btn = qobject_cast<QToolButton *>(toolbar_->widgetForAction(action))) {
                btn->setAutoRaise(true);
                // 原生菜单按钮也是 BTNS_BUTTON，不预留独立下拉箭头宽度；
                // InstantPopup 去掉箭头区并保留点击弹菜单行为。
                if (action->menu())
                    btn->setPopupMode(QToolButton::InstantPopup);
            }
        }
    }
}

void MainWindow::createStatusBar()
{
    pathLabel_ = new QLabel(this);
    eolLabel_ = new QLabel(this);
    lexerLabel_ = new QLabel(this);
    encodingLabel_ = new QLabel(this);
    positionLabel_ = new QLabel(this);
    countLabel_ = new QLabel(this);
    for (QLabel *label : { pathLabel_, eolLabel_, lexerLabel_, encodingLabel_, positionLabel_, countLabel_ })
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);

    statusBar()->addWidget(pathLabel_, 1);
    statusBar()->addPermanentWidget(eolLabel_);
    statusBar()->addPermanentWidget(lexerLabel_);
    statusBar()->addPermanentWidget(encodingLabel_);
    statusBar()->addPermanentWidget(positionLabel_);
    statusBar()->addPermanentWidget(countLabel_);
    statusBar()->setVisible(statusbarVisible_);
    refreshStatus();
}

int MainWindow::toolbarIconCellPx() const
{
    // 与原生 CreateBars() 一致：LargeIconDPI() = 96 * LargeIconScalePrecent (默认 150%) = 144 DPI。
    // Qt6/Windows 的 logicalDpiX() 固定为 96，需乘 devicePixelRatioF() 才是原生 Scintilla_GetWindowDPI() 的物理 DPI。
    const int physicalDpi = qRound(logicalDpiX() * devicePixelRatioF());
    return (physicalDpi >= 144) ? 24 : 16;
}

int MainWindow::toolbarIconSize() const
{
    // 原生 DpiScaleToolBar 默认关闭，图像列表保持条带原始像素尺寸，不随 DPI 二次缩放。
    // 将原生像素尺寸换算成 Qt 逻辑尺寸，保证任意 DPR 下绘制结果都是 cellPx 个物理像素。
    return qMax(1, qRound(toolbarIconCellPx() / devicePixelRatioF()));
}

void MainWindow::loadToolbarIcons()
{
    // 直接使用原生 Toolbar(Toolbar2) BMP 三态图标，按物理 DPI 选择 16px/24px 条带，
    // 并以 devicePixelRatio 精确映射到原生图像列表的物理像素尺寸。
    const int cellPx = toolbarIconCellPx();
    const QString suffix = (cellPx == 24) ? QStringLiteral("2") : QString();
    const QImage normalStrip = loadToolbarStrip(QStringLiteral(":/toolbar/Toolbar%1.bmp").arg(suffix));
    const QImage hotStrip = loadToolbarStrip(QStringLiteral(":/toolbar/Toolbar%1Hot.bmp").arg(suffix));
    const QImage disabledStrip = loadToolbarStrip(QStringLiteral(":/toolbar/Toolbar%1Disabled.bmp").arg(suffix));
    if (normalStrip.isNull() || normalStrip.height() <= 0)
        return;

    const int count = normalStrip.width() / normalStrip.height();

    auto makePixmap = [](const QImage &strip, int index, int targetSize) {
        if (strip.isNull() || strip.height() <= 0)
            return QPixmap();
        const int cell = strip.height();
        if (index < 0 || (index + 1) * cell > strip.width())
            return QPixmap();
        QImage image = strip.copy(index * cell, 0, cell, cell);
        if (targetSize != cell)
            image = image.scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return QPixmap::fromImage(image);
    };

    const qreal dpr = devicePixelRatioF();
    for (int index = 0; index < count; ++index) {
        QIcon icon;
        auto addState = [&](const QImage &strip, QIcon::Mode mode) {
            QPixmap pm = makePixmap(strip, index, cellPx);
            if (!pm.isNull()) {
                pm.setDevicePixelRatio(dpr);
                icon.addPixmap(pm, mode, QIcon::Off);
            }
        };
        addState(normalStrip, QIcon::Normal);
        addState(hotStrip, QIcon::Active);
        addState(disabledStrip, QIcon::Disabled);
        toolbarIcons_.insert(index, icon);
    }
}

void MainWindow::applyAppTheme()
{
    if (dark_) {
        QPalette p(QColor(QStringLiteral("#1b1b1b")));
        p.setColor(QPalette::Window, QColor(QStringLiteral("#1b1b1b")));
        p.setColor(QPalette::WindowText, QColor(QStringLiteral("#dedede")));
        p.setColor(QPalette::Base, QColor(QStringLiteral("#141414")));
        p.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#202020")));
        p.setColor(QPalette::Text, QColor(QStringLiteral("#dedede")));
        p.setColor(QPalette::Button, QColor(QStringLiteral("#2b2b2b")));
        p.setColor(QPalette::ButtonText, QColor(QStringLiteral("#dedede")));
        p.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#2b2b2b")));
        p.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#dedede")));
        p.setColor(QPalette::Highlight, QColor(QStringLiteral("#4f51e0")));
        p.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#ffffff")));
        qApp->setStyle(new ToolbarStyle(QStyleFactory::create(QStringLiteral("Fusion"))));
        qApp->setPalette(p);
        if (toolbar_)
            toolbar_->setStyleSheet(QStringLiteral("QToolBar { border: 0px; }"));
    } else {
        // 亮色也用 Fusion + 显式亮色调色板，避免 macOS 系统暗色外观让工具栏变暗。
        QPalette p(QColor(QStringLiteral("#f0f0f0")));
        p.setColor(QPalette::Window, QColor(QStringLiteral("#f0f0f0")));
        p.setColor(QPalette::WindowText, QColor(QStringLiteral("#000000")));
        p.setColor(QPalette::Base, QColor(QStringLiteral("#ffffff")));
        p.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#f5f5f5")));
        p.setColor(QPalette::Text, QColor(QStringLiteral("#000000")));
        p.setColor(QPalette::Button, QColor(QStringLiteral("#f0f0f0")));
        p.setColor(QPalette::ButtonText, QColor(QStringLiteral("#000000")));
        p.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#ffffdc")));
        p.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#000000")));
        p.setColor(QPalette::Highlight, QColor(QStringLiteral("#3d78c2")));
        p.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#ffffff")));
        qApp->setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
        qApp->setPalette(p);
        if (toolbar_)
            toolbar_->setStyleSheet(QString());
    }
}

void MainWindow::applyTheme(QsciScintilla *editor)
{
    // 暗色沿用 res/StdDarkModeScheme.ini 的 "NewSombra" 配色。
    const QColor fg = dark_ ? QColor(QStringLiteral("#DEDEDE")) : QColor(QStringLiteral("#000000"));
    const QColor bg = dark_ ? QColor(QStringLiteral("#141414")) : QColor(QStringLiteral("#ffffff"));
    const QColor marginFg = dark_ ? QColor(QStringLiteral("#A5FAFA")) : QColor(QStringLiteral("#808080"));
    const QColor marginBg = dark_ ? QColor(QStringLiteral("#454545")) : QColor(QStringLiteral("#f7f7f7"));
    const QColor caretBg = dark_ ? QColor(QStringLiteral("#404013")) : QColor(QStringLiteral("#f0f0f0"));
    const QColor selFg = dark_ ? QColor(QStringLiteral("#F2460D")) : QColor(QStringLiteral("#ffffff"));
    const QColor selBg = dark_ ? QColor(QStringLiteral("#4F51E0")) : QColor(QStringLiteral("#3d78c2"));

    editor->setFont(font_);
    editor->setMarginsFont(font_);
    editor->setColor(fg);
    editor->setPaper(bg);
    editor->setMarginsForegroundColor(marginFg);
    editor->setMarginsBackgroundColor(marginBg);
    editor->setCaretLineBackgroundColor(caretBg);
    editor->setSelectionForegroundColor(selFg);
    editor->setSelectionBackgroundColor(selBg);
    editor->setMatchedBraceForegroundColor(dark_ ? QColor(QStringLiteral("#0DF145")) : QColor(QStringLiteral("#ff0000")));
    editor->setMatchedBraceBackgroundColor(dark_ ? QColor(QStringLiteral("#3d3d3d")) : QColor(QStringLiteral("#e0e0e0")));
    editor->setMarkerForegroundColor(dark_ ? QColor(QStringLiteral("#0DF145")) : QColor(QStringLiteral("#ff0000")), kBookmarkMarker);
    editor->setMarkerBackgroundColor(marginBg, kBookmarkMarker);
    editor->setIndentationGuidesForegroundColor(dark_ ? QColor(QStringLiteral("#555555")) : QColor(QStringLiteral("#c0c0c0")));
    editor->setIndentationGuidesBackgroundColor(bg);
    editor->setEdgeColor(dark_ ? QColor(QStringLiteral("#555555")) : QColor(QStringLiteral("#d0d0d0")));
    editor->setFoldMarginColors(dark_ ? QColor(QStringLiteral("#454545")) : QColor(QStringLiteral("#eeeeee")),
                                dark_ ? QColor(QStringLiteral("#242424")) : QColor(QStringLiteral("#dddddd")));

    if (QsciLexer *lexer = editor->lexer()) {
        lexer->setDefaultFont(font_);
        lexer->setDefaultColor(fg);
        lexer->setDefaultPaper(bg);
        for (int style = 0; style < 128; ++style) {
            if (style != 0 && lexer->description(style).isEmpty())
                continue;
            lexer->setFont(font_, style);
            lexer->setPaper(bg, style);
            QColor c = lexer->color(style);
            if (!c.isValid())
                c = lexer->defaultColor(style);
            if (!c.isValid()) {
                if (!dark_)
                    lexer->setColor(fg, style);
                continue;
            }
            int h, s, l, a;
            c.getHsl(&h, &s, &l, &a);
            if (dark_) {
                if (l < 140) {
                    l = 140 + (l * 80) / 140;
                    lexer->setColor(QColor::fromHsl(h, s, l, a), style);
                }
            } else if (l > 160) {
                // 浅色主题下部分默认样式前景接近白色，改回深色避免不可见文字。
                lexer->setColor(fg, style);
            }
        }
    }
}

void MainWindow::applyEditorSettings(QsciScintilla *editor)
{
    editor->setWrapMode(settings_.wordWrap ? QsciScintilla::WrapWord : QsciScintilla::WrapNone);
    editor->setWrapVisualFlags(settings_.wrapSymbols ? QsciScintilla::WrapFlagByText
                                                     : QsciScintilla::WrapFlagNone);
    editor->setWhitespaceVisibility(settings_.showBlanks ? QsciScintilla::WsVisible
                                                         : QsciScintilla::WsInvisible);
    editor->setEolVisibility(settings_.showEol);
    editor->setIndentationGuides(settings_.indentGuides);
    editor->setBraceMatching(settings_.braceMatching ? QsciScintilla::SloppyBraceMatch
                                                     : QsciScintilla::NoBraceMatch);
    editor->setCaretLineVisible(settings_.caretLine);
    editor->setTabWidth(settings_.tabWidth);
    editor->setIndentationWidth(settings_.tabWidth);
    editor->setIndentationsUseTabs(!settings_.tabsAsSpaces);
    editor->setAutoIndent(settings_.autoIndent);
    editor->setFolding(settings_.folding ? QsciScintilla::BoxedTreeFoldStyle : QsciScintilla::NoFoldStyle);
    editor->setMarginSensitivity(1, settings_.bookmarkMargin);
    editor->setMarginWidth(1, settings_.bookmarkMargin ? QStringLiteral("00") : QStringLiteral("0"));
    editor->SendScintilla(QsciScintillaBase::SCI_SETFOLDFLAGS,
                          QsciScintillaBase::SC_FOLDFLAG_LINEBEFORE_EXPANDED);
    editor->SendScintilla(QsciScintillaBase::SCI_SETZOOM, settings_.zoom);

    if (settings_.longLineMarker) {
        editor->setEdgeColumn(settings_.longLineColumn);
        editor->SendScintilla(QsciScintillaBase::SCI_SETEDGECOLUMN, settings_.longLineColumn);
    } else {
        editor->clearEdgeColumns();
    }
    updateLineNumberWidth(editor);
}

void MainWindow::applyEditorSettingsToAll()
{
    for (int i = 0; i < tabs_->count(); ++i) {
        if (auto *editor = qobject_cast<QsciScintilla *>(tabs_->widget(i))) {
            applyTheme(editor);
            applyEditorSettings(editor);
        }
    }
    if (toolbar_)
        toolbar_->setVisible(toolbarVisible_);
    statusBar()->setVisible(statusbarVisible_);
    if (darkAct_)
        darkAct_->blockSignals(true), darkAct_->setChecked(dark_), darkAct_->blockSignals(false);
    if (onTopAct_)
        onTopAct_->blockSignals(true), onTopAct_->setChecked(alwaysOnTop_), onTopAct_->blockSignals(false);
}

void MainWindow::updateLineNumberWidth(QsciScintilla *editor)
{
    if (!settings_.lineNumbers) {
        editor->setMarginWidth(0, 0);
        return;
    }
    const int digits = QString::number(editor->lines()).size();
    editor->setMarginWidth(0, QString(digits + 2, QLatin1Char('0')));
}

void MainWindow::openFile()
{
    const QStringList paths = QFileDialog::getOpenFileNames(
        this, tr("Open File"), QString(),
        tr("All Files (*);;Text Files (*.txt *.md *.c *.cpp *.h *.py *.js *.json *.xml *.html *.css *.yml)"));
    if (!paths.isEmpty())
        openPaths(paths);
}

void MainWindow::openPaths(const QStringList &paths)
{
    for (const QString &path : paths) {
        if (QsciScintilla *existing = findOpenEditor(path)) {
            tabs_->setCurrentWidget(existing);
            continue;
        }

        QsciScintilla *editor = nullptr;
        if (tabs_->count() == 1) {
            auto *only = qobject_cast<QsciScintilla *>(tabs_->widget(0));
            if (only && states_[only].filePath.isEmpty() && !states_[only].modified &&
                !states_[only].metaModified && only->text().isEmpty()) {
                editor = only;
                states_.remove(editor);
            }
        }
        if (!editor)
            editor = createEditor();

        TabState state;
        states_.insert(editor, state);
        if (!loadFile(editor, path)) {
            states_.remove(editor);
            if (tabs_->indexOf(editor) >= 0)
                tabs_->removeTab(tabs_->indexOf(editor));
            delete editor;
            if (tabs_->count() == 0)
                newFile();
            continue;
        }
        states_[editor].filePath = path;
        applyLexer(editor);
        applyTheme(editor);
        applyEditorSettings(editor);

        if (tabs_->indexOf(editor) < 0)
            tabs_->addTab(editor, QFileInfo(path).fileName());
        else
            tabs_->setTabText(tabs_->indexOf(editor), QFileInfo(path).fileName());
        tabs_->setCurrentWidget(editor);
        updateTabLabel(editor);
        addRecentFile(path);
    }
    updateTitle();
    refreshStatus();
}

QsciScintilla *MainWindow::findOpenEditor(const QString &path) const
{
    const QString canonical = QFileInfo(path).canonicalFilePath();
    for (int i = 0; i < tabs_->count(); ++i) {
        auto *editor = qobject_cast<QsciScintilla *>(tabs_->widget(i));
        if (!editor)
            continue;
        const QString current = states_.value(editor).filePath;
        if (current.isEmpty())
            continue;
        if (!canonical.isEmpty() && QFileInfo(current).canonicalFilePath() == canonical)
            return editor;
        if (QFileInfo(current).absoluteFilePath() == QFileInfo(path).absoluteFilePath())
            return editor;
    }
    return nullptr;
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData() && event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
        return;
    }
    QMainWindow::dragEnterEvent(event);
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QMimeData *mime = event->mimeData();
    if (!mime || !mime->hasUrls()) {
        QMainWindow::dropEvent(event);
        return;
    }
    QStringList paths;
    for (const QUrl &url : mime->urls()) {
        if (url.isLocalFile())
            paths.append(url.toLocalFile());
    }
    if (paths.isEmpty()) {
        QMainWindow::dropEvent(event);
        return;
    }
    openPaths(paths);
    event->acceptProposedAction();
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::DragEnter) {
        auto *drag = static_cast<QDragEnterEvent *>(event);
        if (drag->mimeData() && drag->mimeData()->hasUrls()) {
            drag->acceptProposedAction();
            return true;
        }
    } else if (event->type() == QEvent::Drop) {
        auto *drop = static_cast<QDropEvent *>(event);
        const QMimeData *mime = drop->mimeData();
        if (mime && mime->hasUrls()) {
            QStringList paths;
            for (const QUrl &url : mime->urls()) {
                if (url.isLocalFile())
                    paths.append(url.toLocalFile());
            }
            if (!paths.isEmpty()) {
                openPaths(paths);
                drop->acceptProposedAction();
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

bool MainWindow::loadFile(QsciScintilla *editor, const QString &path, const QString &forcedEncoding)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Notepad11"), tr("Cannot open file:\n%1").arg(path));
        return false;
    }

    const QByteArray data = file.readAll();
    QString text;
    QString encoding;
    if (!forcedEncoding.isEmpty()) {
        if (!TextOps::decodeAs(data, forcedEncoding, &text)) {
            QMessageBox::warning(this, tr("Notepad11"), tr("Cannot decode %1 as %2.").arg(path, forcedEncoding));
            return false;
        }
        encoding = forcedEncoding;
    } else {
        text = TextOps::decodeAuto(data, &encoding);
    }

    const QsciScintilla::EolMode eol = text.contains(QStringLiteral("\r\n")) ? QsciScintilla::EolWindows
                                      : text.contains(QLatin1Char('\r')) ? QsciScintilla::EolMac
                                                                          : QsciScintilla::EolUnix;
    states_[editor].encodingName = encoding;
    states_[editor].metaModified = false;
    states_[editor].lexerName.clear();
    editor->setEolMode(eol);
    editor->setText(text);
    editor->setModified(false);
    return true;
}

bool MainWindow::writeFile(QsciScintilla *editor, const QString &path, bool keepAsCurrent)
{
    QByteArray data;
    const QString encoding = states_[editor].encodingName.isEmpty() ? TextOps::kUtf8
                                                                    : states_[editor].encodingName;
    if (!TextOps::encode(editor->text(), encoding, &data)) {
        QMessageBox::warning(this, tr("Notepad11"),
                             tr("The document cannot be represented in %1. Save it as UTF-8 instead.").arg(encoding));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("Notepad11"), tr("Cannot write file:\n%1").arg(path));
        return false;
    }
    if (file.write(data) != data.size()) {
        QMessageBox::warning(this, tr("Notepad11"), tr("Failed to write file:\n%1").arg(path));
        return false;
    }
    file.close();
    editor->setModified(false);
    states_[editor].metaModified = false;
    if (keepAsCurrent) {
        states_[editor].filePath = path;
        updateTabLabel(editor);
    }
    addRecentFile(path);
    updateTitle();
    statusBar()->showMessage(tr("Saved %1").arg(path), 3000);
    scheduleStatus();
    return true;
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
    if (!writeFile(editor, path))
        return false;
    applyLexer(editor);
    return true;
}

void MainWindow::saveCopy()
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    const QString path = QFileDialog::getSaveFileName(this, tr("Save Copy"), QString(), tr("All Files (*)"));
    if (!path.isEmpty())
        writeFile(editor, path, false);
}

void MainWindow::revertFile()
{
    QsciScintilla *editor = currentEditor();
    if (!editor || states_[editor].filePath.isEmpty())
        return;
    if (isDirty(editor)) {
        const auto ret = QMessageBox::warning(
            this, tr("Notepad11"),
            tr("The document has been modified.\nDiscard changes and reload from disk?"),
            QMessageBox::Yes | QMessageBox::No);
        if (ret != QMessageBox::Yes)
            return;
    }
    loadFile(editor, states_[editor].filePath);
    applyLexer(editor);
    applyTheme(editor);
    refreshStatus();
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
    refreshStatus();
    return true;
}

bool MainWindow::isDirty(QsciScintilla *editor) const
{
    const TabState state = states_.value(editor);
    return state.modified || state.metaModified;
}

bool MainWindow::maybeSaveEditor(QsciScintilla *editor)
{
    if (!isDirty(editor))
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

void MainWindow::printFile()
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    QsciPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, this);
    if (dialog.exec() == QDialog::Accepted)
        printer.printRange(editor);
}

void MainWindow::applyLexer(QsciScintilla *editor)
{
    const QString explicitName = states_.value(editor).lexerName;
    const QString name = explicitName.isEmpty() ? autoLexerNameForPath(states_.value(editor).filePath)
                                                : explicitName;
    QsciLexer *lexer = nullptr;
    if (name != QStringLiteral("Plain Text")) {
        if (const LexerDef *def = findLexerDef(name))
            lexer = def->make();
    }
    editor->setLexer(lexer);
    editor->setProperty("lexerName", name);
    if (lexer) {
        lexer->setDefaultFont(font_);
        applyTheme(editor);
        editor->recolor(0, editor->length());
    }
}

QString MainWindow::lexerDisplayName(QsciScintilla *editor) const
{
    return editor->property("lexerName").toString();
}

QString MainWindow::lineCommentPrefix(QsciScintilla *editor) const
{
    const QString name = editor->property("lexerName").toString();
    if (const LexerDef *def = findLexerDef(name))
        return QLatin1String(def->lineComment);
    return QString();
}

bool MainWindow::streamCommentDelimiters(QsciScintilla *editor, QString *open, QString *close) const
{
    const QString name = editor->property("lexerName").toString();
    if (const LexerDef *def = findLexerDef(name)) {
        *open = QLatin1String(def->blockOpen);
        *close = QLatin1String(def->blockClose);
        return !open->isEmpty() && !close->isEmpty();
    }
    return false;
}

QString MainWindow::eolString(QsciScintilla *editor) const
{
    switch (editor->eolMode()) {
    case QsciScintilla::EolWindows: return QStringLiteral("\r\n");
    case QsciScintilla::EolMac: return QStringLiteral("\r");
    default: return QStringLiteral("\n");
    }
}

void MainWindow::setEolMode(int mode)
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    editor->convertEols(static_cast<QsciScintilla::EolMode>(mode));
    refreshStatus();
}

void MainWindow::setDocumentEncoding(const QString &encoding)
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    states_[editor].encodingName = encoding;
    states_[editor].metaModified = true;
    updateTitle();
    refreshStatus();
}

void MainWindow::reloadWithEncoding(const QString &encoding)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || states_[editor].filePath.isEmpty())
        return;
    if (isDirty(editor)) {
        const auto ret = QMessageBox::warning(this, tr("Notepad11"),
                                              tr("Discard changes and reopen with %1?").arg(encoding),
                                              QMessageBox::Yes | QMessageBox::No);
        if (ret != QMessageBox::Yes)
            return;
    }
    loadFile(editor, states_[editor].filePath, encoding);
    applyLexer(editor);
    applyTheme(editor);
    refreshStatus();
}

void MainWindow::transformSelection(const std::function<QString(const QString &)> &fn)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || !editor->hasSelectedText()) {
        statusBar()->showMessage(tr("No text selected"), 3000);
        return;
    }
    editor->replace(fn(editor->selectedText()));
}

void MainWindow::transformLines(const std::function<QString(const QString &, const QString &)> &fn,
                                bool wholeDocumentWithoutSelection)
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;

    int first = 0;
    int last = 0;
    if (editor->hasSelectedText()) {
        int fromLine = 0, fromIndex = 0, toLine = 0, toIndex = 0;
        editor->getSelection(&fromLine, &fromIndex, &toLine, &toIndex);
        first = fromLine;
        last = toLine;
        if (toIndex == 0 && toLine > fromLine)
            --last;
    } else if (wholeDocumentWithoutSelection) {
        last = editor->lines() - 1;
    } else {
        editor->getCursorPosition(&first, &last);
    }
    if (first < 0 || last < first)
        return;

    const int startPos = static_cast<int>(editor->SendScintilla(QsciScintillaBase::SCI_POSITIONFROMLINE, first));
    const int endPos = static_cast<int>(editor->SendScintilla(QsciScintillaBase::SCI_GETLINEENDPOSITION, last));
    const QString block = editor->text(startPos, endPos);
    const QString newBlock = fn(block, eolString(editor));

    const int lastIndex = static_cast<int>(editor->SendScintilla(QsciScintillaBase::SCI_GETLINEENDPOSITION, last)) -
                          static_cast<int>(editor->SendScintilla(QsciScintillaBase::SCI_POSITIONFROMLINE, last));
    editor->beginUndoAction();
    editor->setSelection(first, 0, last, lastIndex);
    editor->replace(newBlock);
    editor->endUndoAction();
    scheduleStatus();
}

void MainWindow::toggleStreamComment()
{
    QsciScintilla *editor = currentEditor();
    if (!editor || !editor->hasSelectedText())
        return;
    QString open, close;
    if (!streamCommentDelimiters(editor, &open, &close)) {
        statusBar()->showMessage(tr("Block comments are not defined for this syntax"), 3000);
        return;
    }
    transformSelection([open, close](const QString &s) {
        const QString trimmed = s.trimmed();
        if (trimmed.startsWith(open) && trimmed.endsWith(close) && trimmed.size() >= open.size() + close.size())
            return trimmed.mid(open.size(), trimmed.size() - open.size() - close.size()).trimmed();
        return open + s + close;
    });
}

void MainWindow::insertText(const QString &text)
{
    if (QsciScintilla *editor = currentEditor())
        editor->insert(text);
}

void MainWindow::toggleBookmark()
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    int line = 0, index = 0;
    editor->getCursorPosition(&line, &index);
    const int mask = static_cast<int>(editor->SendScintilla(QsciScintillaBase::SCI_MARKERGET, line));
    if (mask & (1 << kBookmarkMarker))
        editor->markerDelete(line, kBookmarkMarker);
    else
        editor->markerAdd(line, kBookmarkMarker);
}

void MainWindow::gotoBookmark(bool forward)
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    int line = 0, index = 0;
    editor->getCursorPosition(&line, &index);
    int next = forward ? editor->markerFindNext(line + 1, 1 << kBookmarkMarker)
                       : editor->markerFindPrevious(line - 1, 1 << kBookmarkMarker);
    if (next < 0)
        next = forward ? editor->markerFindNext(0, 1 << kBookmarkMarker)
                       : editor->markerFindPrevious(editor->lines() - 1, 1 << kBookmarkMarker);
    if (next >= 0) {
        editor->setCursorPosition(next, 0);
        editor->ensureLineVisible(next);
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
            { "Yellow", "#ffeb3b" }, { "Green", "#8bc34a" }, { "Cyan", "#4dd0e1" },
            { "Red", "#ef5350" }, { "Orange", "#ff9800" }, { "Violet", "#ab47bc" },
        };
        for (const auto &p : presets) {
            hl->addAction(tr(p.label), this, [this, editor, p] {
                highlightAll(editor, QColor(QLatin1String(p.color)));
            });
        }
        hl->addSeparator();
        hl->addAction(tr("Custom color..."), this, [this, editor] {
            const QColor c = QColorDialog::getColor(QColor(QStringLiteral("#ffeb3b")), this, tr("Highlight color"));
            if (c.isValid())
                highlightAll(editor, c);
        });
        hl->addSeparator();
        hl->addAction(tr("Clear highlight"), this, [this, editor] { clearHighlight(editor); });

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
    editor->SendScintilla(QsciScintillaBase::SCI_INDICSETALPHA, kHighlightIndicator, 120);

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

bool MainWindow::findInEditor(QsciScintilla *editor, const QString &text, const SearchOptions &opts, bool forward)
{
    int line = 0, index = 0;
    if (editor->hasSelectedText()) {
        int toLine = 0, toIndex = 0;
        editor->getSelection(&line, &index, &toLine, &toIndex);
        if (!forward) {
            line = toLine;
            index = toIndex;
        }
    } else {
        editor->getCursorPosition(&line, &index);
    }
    const bool found = editor->findFirst(text, opts.regex, opts.caseSensitive, opts.wholeWord,
                                         opts.wrap, forward, line, index);
    if (found)
        editor->setFocus();
    else
        statusBar()->showMessage(tr("Text not found"), 3000);
    return found;
}

void MainWindow::onFindRequested(const QString &text, const SearchOptions &opts)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || text.isEmpty())
        return;
    lastFindText_ = text;
    lastFindOpts_ = opts;
    findInEditor(editor, text, opts, true);
}

void MainWindow::findNext()
{
    if (lastFindText_.isEmpty()) {
        showFindDialog();
        return;
    }
    if (QsciScintilla *editor = currentEditor())
        findInEditor(editor, lastFindText_, lastFindOpts_, true);
}

void MainWindow::findPrevious()
{
    if (lastFindText_.isEmpty()) {
        showFindDialog();
        return;
    }
    if (QsciScintilla *editor = currentEditor())
        findInEditor(editor, lastFindText_, lastFindOpts_, false);
}

void MainWindow::findSelected(bool forward)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || !editor->hasSelectedText())
        return;
    lastFindText_ = editor->selectedText();
    lastFindOpts_ = SearchOptions();
    findInEditor(editor, lastFindText_, lastFindOpts_, forward);
}

void MainWindow::onFindAllRequested(const QString &text, const SearchOptions &opts)
{
    QsciScintilla *editor = currentEditor();
    results_->clear();
    if (!editor || text.isEmpty()) {
        resultsDock_->show();
        return;
    }
    lastFindText_ = text;
    lastFindOpts_ = opts;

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
    lastFindText_ = text;
    lastReplaceText_ = replacement;
    lastFindOpts_ = opts;
    if (editor->selectedText() == text)
        editor->replace(replacement);
    findInEditor(editor, text, opts, true);
}

void MainWindow::replaceNext()
{
    QsciScintilla *editor = currentEditor();
    if (!editor || lastFindText_.isEmpty()) {
        showReplaceDialog();
        return;
    }
    if (editor->hasSelectedText() && editor->selectedText() == lastFindText_)
        editor->replace(lastReplaceText_);
    findInEditor(editor, lastFindText_, lastFindOpts_, true);
}

void MainWindow::onReplaceAllRequested(const QString &text, const QString &replacement, const SearchOptions &opts)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || text.isEmpty())
        return;
    lastFindText_ = text;
    lastReplaceText_ = replacement;
    lastFindOpts_ = opts;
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

void MainWindow::gotoLine()
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    bool ok = false;
    const QString input = QInputDialog::getText(this, tr("Goto Line"),
                                                tr("Line[, column]:"), QLineEdit::Normal,
                                                QStringLiteral("1"), &ok);
    if (!ok || input.isEmpty())
        return;
    const QStringList parts = input.split(QLatin1Char(','), Qt::SkipEmptyParts);
    bool lineOk = false;
    int line = parts.value(0).trimmed().toInt(&lineOk) - 1;
    if (!lineOk || line < 0 || line >= editor->lines())
        return;
    int index = 0;
    if (parts.size() > 1) {
        bool colOk = false;
        index = parts.value(1).trimmed().toInt(&colOk) - 1;
        if (colOk && index < 0)
            index = 0;
    }
    editor->setCursorPosition(line, index);
    editor->ensureLineVisible(line);
    editor->setFocus();
}

void MainWindow::rebuildEncodingMenus()
{
    if (!reloadEncodingMenu_ || !setEncodingMenu_)
        return;
    reloadEncodingMenu_->clear();
    setEncodingMenu_->clear();
    const QStringList encodings = TextOps::availableEncodings();
    for (const QString &enc : encodings) {
        reloadEncodingMenu_->addAction(enc, this, [this, enc] { reloadWithEncoding(enc); });
        setEncodingMenu_->addAction(enc, this, [this, enc] { setDocumentEncoding(enc); });
    }
}

void MainWindow::rebuildSyntaxMenu()
{
    if (!syntaxMenu_)
        return;
    syntaxMenu_->clear();
    QActionGroup *group = new QActionGroup(syntaxMenu_);
    group->setExclusive(true);

    QAction *autoAct = syntaxMenu_->addAction(tr("&Auto detect by file extension"));
    autoAct->setCheckable(true);
    autoAct->setActionGroup(group);
    connect(autoAct, &QAction::triggered, this, [this] {
        QsciScintilla *editor = currentEditor();
        if (!editor)
            return;
        states_[editor].lexerName.clear();
        applyLexer(editor);
        refreshStatus();
    });

    QAction *plainAct = syntaxMenu_->addAction(tr("&Plain Text"));
    plainAct->setCheckable(true);
    plainAct->setActionGroup(group);
    connect(plainAct, &QAction::triggered, this, [this] {
        QsciScintilla *editor = currentEditor();
        if (!editor)
            return;
        states_[editor].lexerName = QStringLiteral("Plain Text");
        applyLexer(editor);
        refreshStatus();
    });

    syntaxMenu_->addSeparator();
    const QString current = currentEditor() ? currentEditor()->property("lexerName").toString() : QString();
    const bool explicitAuto = currentEditor() ? states_[currentEditor()].lexerName.isEmpty() : false;
    autoAct->setChecked(explicitAuto);
    plainAct->setChecked(!explicitAuto && current == QStringLiteral("Plain Text"));

    for (const LexerDef &def : lexerDefs()) {
        const QString name = QLatin1String(def.name);
        QAction *action = syntaxMenu_->addAction(name);
        action->setCheckable(true);
        action->setActionGroup(group);
        action->setChecked(!explicitAuto && current == name);
        connect(action, &QAction::triggered, this, [this, name] {
            QsciScintilla *editor = currentEditor();
            if (!editor)
                return;
            states_[editor].lexerName = name;
            applyLexer(editor);
            refreshStatus();
        });
    }
}

void MainWindow::addRecentFile(const QString &path)
{
    if (path.isEmpty())
        return;
    recentFiles_.removeAll(path);
    recentFiles_.prepend(path);
    recentFiles_ = recentFiles_.mid(0, 20);
    saveSettings();
}

void MainWindow::rebuildRecentMenu()
{
    if (!recentMenu_)
        return;
    recentMenu_->clear();
    if (recentFiles_.isEmpty()) {
        QAction *empty = recentMenu_->addAction(tr("(empty)"));
        empty->setEnabled(false);
        return;
    }
    for (const QString &path : recentFiles_) {
        recentMenu_->addAction(QFileInfo(path).fileName(), this, [this, path] { openPaths({ path }); });
    }
    recentMenu_->addSeparator();
    recentMenu_->addAction(tr("Clear Recent List"), this, [this] {
        recentFiles_.clear();
        saveSettings();
    });
}

void MainWindow::rebuildFavoritesMenu()
{
    if (!favoritesMenu_)
        return;
    while (favoritesMenu_->actions().size() > 2)
        favoritesMenu_->removeAction(favoritesMenu_->actions().last());
    if (favorites_.isEmpty()) {
        QAction *empty = favoritesMenu_->addAction(tr("(empty)"));
        empty->setEnabled(false);
        return;
    }
    for (const QString &path : favorites_) {
        favoritesMenu_->addAction(QFileInfo(path).fileName(), this, [this, path] { openPaths({ path }); });
    }
}

void MainWindow::showDocumentStatistics()
{
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    const QString text = editor->text();
    static const QRegularExpression wordRe(QStringLiteral("\\b\\w+\\b"));
    int words = 0;
    QRegularExpressionMatchIterator it = wordRe.globalMatch(text);
    while (it.hasNext()) {
        it.next();
        ++words;
    }
    const int chars = static_cast<int>(editor->SendScintilla(QsciScintillaBase::SCI_COUNTCHARACTERS));
    QMessageBox box(this);
    box.setWindowTitle(tr("Document Statistics"));
    box.setIcon(QMessageBox::NoIcon);
    box.setText(tr("Lines: %1\nCharacters: %2\nWords: %3\nBytes (UTF-8): %4")
                    .arg(editor->lines())
                    .arg(chars)
                    .arg(words)
                    .arg(text.toUtf8().size()));
    box.exec();
}

void MainWindow::openContainingFolder()
{
    QString dir;
    QsciScintilla *editor = currentEditor();
    if (editor && !states_[editor].filePath.isEmpty())
        dir = QFileInfo(states_[editor].filePath).absolutePath();
    if (dir.isEmpty())
        dir = QDir::homePath();
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void MainWindow::executeDocument()
{
    QsciScintilla *editor = currentEditor();
    if (!editor || states_[editor].filePath.isEmpty())
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(states_[editor].filePath));
}

void MainWindow::copyPathToClipboard(int kind)
{
    QsciScintilla *editor = currentEditor();
    if (!editor || states_[editor].filePath.isEmpty())
        return;
    const QFileInfo info(states_[editor].filePath);
    const QString value = kind == 0 ? info.fileName()
                          : kind == 1 ? info.absolutePath()
                                      : info.absoluteFilePath();
    QApplication::clipboard()->setText(value);
}

void MainWindow::scheduleStatus()
{
    if (statusTimer_)
        statusTimer_->start();
}

void MainWindow::refreshStatus()
{
    if (!pathLabel_)
        return;
    QsciScintilla *editor = currentEditor();
    if (!editor)
        return;
    int line = 0, index = 0;
    editor->getCursorPosition(&line, &index);
    const int pos = static_cast<int>(editor->SendScintilla(QsciScintillaBase::SCI_GETCURRENTPOS)) + 1;
    const TabState state = states_.value(editor);

    const QString path = state.filePath.isEmpty() ? tr("Untitled") : state.filePath;
    pathLabel_->setText(path);
    pathLabel_->setToolTip(path);

    QString eol;
    switch (editor->eolMode()) {
    case QsciScintilla::EolWindows: eol = tr("Windows"); break;
    case QsciScintilla::EolMac: eol = tr("Mac"); break;
    default: eol = tr("Linux"); break;
    }
    eolLabel_->setText(eol);
    lexerLabel_->setText(lexerDisplayName(editor));
    encodingLabel_->setText(state.encodingName.isEmpty() ? TextOps::kUtf8 : state.encodingName);
    positionLabel_->setText(tr("Row: %1 | Col: %2 | Pos: %3").arg(line + 1).arg(index + 1).arg(pos));
    countLabel_->setText(tr("%1 lines | %2 chars")
                             .arg(editor->lines())
                             .arg(static_cast<int>(editor->SendScintilla(QsciScintillaBase::SCI_COUNTCHARACTERS))));
    updateToolbarStates();
}

void MainWindow::updateToolbarStates()
{
    // Mirror native _UpdateToolbarDelayed() (src/Notepad11.c:6361): disabled
    // actions render the gray ToolbarDisabled.bmp icons instead of the colored ones.
    QsciScintilla *editor = currentEditor();
    const bool hasFile = editor && !states_.value(editor).filePath.isEmpty();
    const bool hasText = editor && editor->length() > 0;
    const bool readOnly = editor && editor->isReadOnly();
    const bool hasSelection = editor && !editor->selectedText().isEmpty();
    const bool dirty = editor && isDirty(editor);

    auto setEnabled = [this](int index, bool enabled) {
        if (QAction *action = toolbarActions_.value(index))
            action->setEnabled(enabled);
    };
    setEnabled(22, hasFile);
    setEnabled(3, dirty);
    setEnabled(27, !recentFiles_.isEmpty());
    setEnabled(4, editor && editor->isUndoAvailable() && !readOnly);
    setEnabled(5, editor && editor->isRedoAvailable() && !readOnly);
    setEnabled(8, !readOnly);
    setEnabled(6, hasSelection && !readOnly);
    setEnabled(7, hasSelection && !readOnly);
    setEnabled(24, hasText);
    setEnabled(9, hasText);
    setEnabled(10, hasText && !readOnly);
    setEnabled(23, hasText && settings_.folding);
}

void MainWindow::updateTitle()
{
    QsciScintilla *editor = currentEditor();
    QString path = tr("Untitled");
    if (editor && !states_[editor].filePath.isEmpty())
        path = states_[editor].filePath;
    if (editor && isDirty(editor))
        path += QLatin1Char('*');
    setWindowTitle(QStringLiteral("%1 - Notepad11").arg(path));
}

void MainWindow::updateTabLabel(QsciScintilla *editor)
{
    const int index = tabs_->indexOf(editor);
    if (index < 0)
        return;
    const TabState state = states_.value(editor);
    QString name = state.filePath.isEmpty() ? tr("Untitled") : QFileInfo(state.filePath).fileName();
    if (isDirty(editor))
        name += QLatin1Char('*');
    tabs_->setTabText(index, name);
    tabs_->setTabToolTip(index, state.filePath);
}

void MainWindow::about()
{
    QMessageBox box(this);
    box.setWindowTitle(tr("About Notepad11"));
    const qreal dpr = devicePixelRatioF();
    QPixmap aboutPm = QPixmap(QStringLiteral(":/logo/logo_hires"))
                          .scaled(int(64 * dpr), int(64 * dpr), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    aboutPm.setDevicePixelRatio(dpr);
    box.setIconPixmap(aboutPm);
    box.setText(tr("<b>Notepad11</b> v%1<br>A Qt/QScintilla cross-platform text editor.")
                    .arg(QStringLiteral(APP_VERSION)));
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

void MainWindow::closeEvent(QCloseEvent *event)
{
    for (int i = 0; i < tabs_->count(); ++i) {
        if (auto *editor = qobject_cast<QsciScintilla *>(tabs_->widget(i))) {
            if (!maybeSaveEditor(editor)) {
                event->ignore();
                return;
            }
        }
    }
    qApp->removeEventFilter(this);
    saveSettings();
    event->accept();
}
