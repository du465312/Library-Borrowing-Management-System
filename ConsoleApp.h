/*
 * 控制台界面类：组织四类菜单、检查输入格式、调用业务接口并提示结果。
 * 它包含一个 Library 对象，但借阅上限等业务规则由 Library 处理。
 */
#ifndef CONSOLEAPP_H
#define CONSOLEAPP_H

#include "Library.h"
#include <string>

class ConsoleApp {
private:
    // 组合关系：控制台应用拥有业务对象，生命周期由成员对象自动管理。
    Library library;
    std::string dataFile;

    // 格式校验只检查输入能否解析，具体数量和业务限制由 Library 再检查。
    static int readInt(const std::string& prompt);
    static std::string readText(const std::string& prompt);
    static void printStatus(LibraryStatus status, const std::string& successMessage);
    bool saveData() const;
    // 四个子菜单循环执行，输入 0 返回主菜单。
    void userMenu();
    void resourceMenu();
    void borrowingMenu();
    void dataMenu();

    void addUser();
    void editUser();
    void addResource();
    void showUsers() const;
    void showResource() const;
    void showResources() const;
    void changeCopies(bool increase);
    void removeResource();
    void borrowResource();
    void returnResource();
    void showRecords() const;

public:
    // explicit 防止字符串被隐式转换成 ConsoleApp；未指定时使用当前目录下的数据文件。
    explicit ConsoleApp(const std::string& dataFile = "library_data.txt");
    int run();
    // 内存演示：建立独立的 Library，展示多态和借还，不加载或保存用户数据。
    static void runDemo();
};

#endif
