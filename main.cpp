/*
 * 控制台程序入口：配置中文编码，选择正常菜单或内存演示模式。
 */
#include "ConsoleApp.h"
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

// argc 是命令行参数数量，argv 保存各参数；程序名通常位于 argv[0]。
int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Windows 下把控制台输入输出设为 UTF-8，配合源码和字符串中的中文。
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // 传入 --demo 则只演示内存中的借还流程，不读写 library_data.txt。
    if (argc > 1 && std::string(argv[1]) == "--demo") {
        ConsoleApp::runDemo();
        return 0;
    }
    // 创建控制台应用并运行主菜单；返回值交给操作系统作为退出状态。
    return ConsoleApp().run();
}
