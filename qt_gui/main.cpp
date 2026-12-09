#include "mainwindow.h"
#include <QApplication>
#include <QTimer>
#include <QStringList>
#include <QTabWidget>

int main(int argc, char* argv[]) {
    // QApplication 管理 Qt 事件分发、窗口等资源，需要先于窗口创建。
    QApplication app(argc, argv);
    MainWindow window;
    const QStringList args = app.arguments();
    // 调试参数 --tab 可指定标签页；精简版只有一个借阅页。
    const int tab = args.indexOf("--tab");
    if (tab >= 0 && tab + 1 < args.size()) {
        if (QTabWidget* tabs = window.findChild<QTabWidget*>("mainTabs"))
            tabs->setCurrentIndex(args[tab + 1].toInt());
    }
    window.show();
    // 辅助验证参数 --screenshot：窗口显示后延时截图，再退出事件循环。
    const int screenshot = args.indexOf("--screenshot");
    if (screenshot >= 0 && screenshot + 1 < args.size()) {
        const QString filename = args[screenshot + 1];
        QTimer::singleShot(300, &app, [&]() {
            window.grab().save(filename);
            app.quit();
        });
    }
    // 进入事件循环，持续响应鼠标、键盘和信号；窗口关闭或 quit 后返回。
    return app.exec();
}
