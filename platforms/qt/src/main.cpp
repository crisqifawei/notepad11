#include "MainWindow.h"

#include <QApplication>
#include <QEvent>
#include <QFileOpenEvent>
#include <QIcon>

namespace {

// 继承 QApplication 以接收 macOS 的"打开文件"事件 (QFileOpenEvent)，
// 这样应用运行期间双击 / 右键打开文件也能在当前窗口里打开。
class App : public QApplication
{
public:
    using QApplication::QApplication;

    void setMainWindow(MainWindow *window) { window_ = window; }

protected:
    bool event(QEvent *event) override
    {
        if (event->type() == QEvent::FileOpen) {
            auto *fileEvent = static_cast<QFileOpenEvent *>(event);
            if (window_ && !fileEvent->file().isEmpty())
                window_->openPaths({ fileEvent->file() });
            return true;
        }
        return QApplication::event(event);
    }

private:
    MainWindow *window_ = nullptr;
};

} // namespace

int main(int argc, char *argv[])
{
    App app(argc, argv);
    app.setApplicationName(QStringLiteral("Notepad11"));
    app.setOrganizationName(QStringLiteral("Notepad11"));
    app.setWindowIcon(QIcon(QStringLiteral(":/logo/logo")));

    MainWindow window;
    app.setMainWindow(&window);

    // 冷启动（应用未运行）时双击文件，macOS 会把文件路径作为命令行参数传入；
    // 过滤掉以 '-' 开头的 Qt 自身选项。
    QStringList initialFiles;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (!arg.startsWith(QLatin1Char('-')))
            initialFiles.append(arg);
    }
    if (!initialFiles.isEmpty())
        window.openPaths(initialFiles);

    window.show();
    return app.exec();
}
