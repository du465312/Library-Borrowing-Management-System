/*
 * 控制台交互实现：读取输入 → 调用 Library → 将状态码翻译为中文提示。
 * 四类菜单分别管理用户、资源、借阅归还和数据。
 */
#include "ConsoleApp.h"
#include "LibraryStorage.h"
#include <iostream>
#include <stdexcept>
using namespace std;

// 构造函数只记录数据文件路径；实际加载在 run 中执行。
ConsoleApp::ConsoleApp(const string& dataFile)
    : dataFile(dataFile) {}

// 循环读取整行并尝试转换为 int；不是有效整数就提示重输。
// 输入结束（例如关闭输入流）抛异常，由 run 统一处理退出保存。
int ConsoleApp::readInt(const string& prompt) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) throw runtime_error("输入结束");
        try {
            // used 接收 stoi 实际转换的字符数，用于拒绝数字后面的非空白垃圾字符。
            size_t used = 0;
            const int value = stoi(line, &used);
            if (line.find_first_not_of(" \t\r", used) == string::npos) return value;
        } catch (const exception&) {}
        cout << "请输入有效整数。" << endl;
    }
}

// 读取允许含空格的完整一行；只由空格/制表符组成的内容视为空。
string ConsoleApp::readText(const string& prompt) {
    while (true) {
        cout << prompt;
        string value;
        if (!getline(cin, value)) throw runtime_error("输入结束");
        if (value.find_first_not_of(" \t\r") != string::npos) return value;
        cout << "内容不能为空。" << endl;
    }
}

// 把业务状态翻译成用户提示；核心业务类无需依赖控制台输出。
void ConsoleApp::printStatus(LibraryStatus status, const string& successMessage) {
    switch (status) {
    case LibraryStatus::Success: cout << "[成功] " << successMessage << endl; break;
    case LibraryStatus::InvalidInput: cout << "[错误] 输入内容或数量无效。" << endl; break;
    case LibraryStatus::NotFound: cout << "[错误] 用户、资源或借阅记录不存在。" << endl; break;
    case LibraryStatus::Unavailable: cout << "[错误] 该资源已全部借出。" << endl; break;
    case LibraryStatus::BorrowLimitReached: cout << "[错误] 用户借阅数量已达上限。" << endl; break;
    case LibraryStatus::ResourceInUse: cout << "[错误] 资源尚未全部归还，不能删除。" << endl; break;
    case LibraryStatus::AlreadyReturned: cout << "[错误] 该记录已经归还。" << endl; break;
    case LibraryStatus::InvalidState: cout << "[错误] 当前数据状态异常，操作未完成。" << endl; break;
    }
}

// 界面读取身份、学号/工号、姓名和上限；输入 0 表示采用身份默认上限。
void ConsoleApp::addUser() {
    const int choice = readInt("身份：1 学生，2 教师：");
    if (choice != 1 && choice != 2) {
        cout << "[错误] 身份无效。" << endl;
        return;
    }
    const UserRole role = choice == 2 ? UserRole::Teacher : UserRole::Student;
    const string username = readText("学号/工号：");
    const string name = readText("姓名：");
    const int limit = readInt("最大借阅数量（0 使用身份默认值）：");
    printStatus(library.addUser(username, name,
                                limit == 0 ? User::defaultBorrowLimit(role) : limit, role),
                "用户添加成功。");
}

// 先查找用户展示旧信息，再收集新数据；能否降低上限由 Library 判断。
void ConsoleApp::editUser() {
    const int id = readInt("用户ID：");
    const User* user = library.findUser(id);
    if (!user) { printStatus(LibraryStatus::NotFound, ""); return; }
    user->display(cout);
    const int choice = readInt("新身份：1 学生，2 教师：");
    if (choice != 1 && choice != 2) {
        cout << "[错误] 身份无效。" << endl;
        return;
    }
    const UserRole role = choice == 2 ? UserRole::Teacher : UserRole::Student;
    const string name = readText("新姓名：");
    const int limit = readInt("新借阅上限（0 使用身份默认值）：");
    printStatus(library.updateUser(id, name, role,
                                   limit == 0 ? User::defaultBorrowLimit(role) : limit),
                "用户信息已更新。");
}

// 用户选择资源类型后填写对应字段，分别调用三种业务添加接口。
void ConsoleApp::addResource() {
    const int type = readInt("资源类型：1 普通图书，2 杂志，3 电子资源：");
    if (type < 1 || type > 3) {
        cout << "[错误] 资源类型无效。" << endl;
        return;
    }

    const string title = readText("名称：");
    const int copies = type == 3 ? 1 : readInt("总数量：");
    LibraryStatus status = LibraryStatus::InvalidInput;
    if (type == 1) {
        const string isbn = readText("ISBN：");
        const string author = readText("作者：");
        const string publisher = readText("出版社：");
        status = library.addBook(isbn, title, author, publisher, copies);
    } else if (type == 2) {
        const string issn = readText("ISSN：");
        const string issue = readText("期号：");
        const string publisher = readText("出版社：");
        status = library.addMagazine(title, issn, issue, publisher, copies);
    } else {
        const string url = readText("访问地址：");
        const string format = readText("文件格式：");
        status = library.addElectronicResource(title, url, format, copies);
    }
    printStatus(status, "资源添加成功。");
}

// 遍历值对象容器，使用引用避免逐个复制 User。
void ConsoleApp::showUsers() const {
    if (library.getUsers().empty()) {
        cout << "暂无用户" << endl;
        return;
    }
    cout << "===== 用户列表 =====" << endl;
    for (const auto& user : library.getUsers()) user.display(cout);
    cout << "====================" << endl;
}

// 按 ID 查询，先检查返回指针非空，再调用显示函数。
void ConsoleApp::showResource() const {
    const Resource* resource = library.findResource(readInt("资源ID："));
    if (resource) resource->display(cout);
    else cout << "[错误] 资源不存在。" << endl;
}

// 答辩多态展示位置：容器元素都是基类智能指针，display 按实际资源类型执行。
void ConsoleApp::showResources() const {
    if (library.getResources().empty()) {
        cout << "暂无资源" << endl;
        return;
    }
    for (const auto& resource : library.getResources()) resource->display(cout);
}

// 界面输入正的变化数量，再由 increase 决定传入业务层的正负号。
void ConsoleApp::changeCopies(bool increase) {
    const int id = readInt("资源ID：");
    const int count = readInt("变更数量（大于0）：");
    if (count <= 0) {
        cout << "[错误] 数量必须大于0。" << endl;
        return;
    }
    const int change = increase ? count : -count;
    printStatus(library.changeResourceCopies(id, change), "资源数量已更新。");
}

// 界面只传资源 ID；是否仍在借出、是否可删除由业务层决定。
void ConsoleApp::removeResource() {
    printStatus(library.removeResource(readInt("资源ID：")), "资源已删除。");
}

// 取得用户和资源 ID 后调用借阅；成功时展示本次新增记录的借阅和应还日期。
void ConsoleApp::borrowResource() {
    const int userId = readInt("用户ID：");
    const int resourceId = readInt("资源ID：");
    const LibraryStatus status = library.borrowResource(userId, resourceId);
    printStatus(status, "借阅成功。");
    if (status == LibraryStatus::Success) {
        const BorrowRecord& record = library.getRecords().back();
        cout << "  借阅日期: " << record.getBorrowDate()
             << " | 应还日期: " << record.getDueDate() << endl;
    }
}

// 输入借阅记录 ID，定位一次借阅；归还并不删除资源或历史记录。
void ConsoleApp::returnResource() {
    printStatus(library.returnResource(readInt("借阅记录ID：")), "归还成功。");
}

// 遍历历史记录，显示每次借阅以及当前归还状态。
void ConsoleApp::showRecords() const {
    if (library.getRecords().empty()) {
        cout << "暂无借阅记录" << endl;
        return;
    }
    cout << "===== 借阅记录 =====" << endl;
    for (const auto& record : library.getRecords()) record.display(cout);
    cout << "====================" << endl;
}

// 把保存工作交给存储层，返回 true/false 供菜单显示结果。
bool ConsoleApp::saveData() const {
    return LibraryStorage::save(library, dataFile);
}

// 子菜单循环：break 仅退出 switch，return 才退出本函数并回到主菜单。
void ConsoleApp::userMenu() {
    while (true) {
        cout << "\n--- 用户管理 ---\n1 添加用户\n2 查看用户\n3 修改用户\n0 返回主菜单\n";
        switch (readInt("请选择：")) {
        case 0: return;
        case 1: addUser(); break;
        case 2: showUsers(); break;
        case 3: editUser(); break;
        default: cout << "没有这个选项。" << endl;
        }
    }
}

// 资源管理集中在一个子菜单，三类资源共用查看、数量调整和删除操作。
void ConsoleApp::resourceMenu() {
    while (true) {
        cout << "\n--- 资源管理 ---\n1 添加资源\n2 查看全部资源\n3 按ID查看资源\n"
             << "4 增加数量\n5 减少数量\n6 删除资源\n0 返回主菜单\n";
        switch (readInt("请选择：")) {
        case 0: return;
        case 1: addResource(); break;
        case 2: showResources(); break;
        case 3: showResource(); break;
        case 4: changeCopies(true); break;
        case 5: changeCopies(false); break;
        case 6: removeResource(); break;
        default: cout << "没有这个选项。" << endl;
        }
    }
}

// 借阅、归还、查看记录构成完整借阅流程。
void ConsoleApp::borrowingMenu() {
    while (true) {
        cout << "\n--- 借阅归还 ---\n1 借阅资源\n2 归还资源\n3 查看借阅记录\n0 返回主菜单\n";
        switch (readInt("请选择：")) {
        case 0: return;
        case 1: borrowResource(); break;
        case 2: returnResource(); break;
        case 3: showRecords(); break;
        default: cout << "没有这个选项。" << endl;
        }
    }
}

// 手动保存写入当前状态；重新加载成功时用文件内容覆盖当前内存修改。
void ConsoleApp::dataMenu() {
    while (true) {
        cout << "\n--- 数据管理 ---\n1 保存数据\n2 重新加载（覆盖未保存修改）\n0 返回主菜单\n";
        switch (readInt("请选择：")) {
        case 0: return;
        case 1:
            cout << (saveData() ? "[成功] 数据已保存。" : "[错误] 数据保存失败。") << endl;
            break;
        case 2:
            cout << (LibraryStorage::load(library, dataFile)
                ? "[成功] 数据已重新加载。" : "[错误] 数据文件不存在或格式错误。") << endl;
            break;
        default: cout << "没有这个选项。" << endl;
        }
    }
}

// 启动先尝试恢复历史数据；主循环根据选择进入四个子菜单。
int ConsoleApp::run() {
    if (LibraryStorage::load(library, dataFile)) cout << "[成功] 已恢复历史数据。" << endl;
    else cout << "[提示] 未加载历史数据，将从空系统开始。" << endl;
    try {
        while (true) {
            cout << "\n===== 图书馆借阅管理系统 =====\n"
                 << "1 用户管理\n2 资源管理\n3 借阅归还\n4 数据管理\n0 保存并退出\n";
            switch (readInt("请选择：")) {
            case 0:
                cout << (saveData() ? "[成功] 数据已保存。" : "[错误] 数据保存失败。") << endl;
                return 0;
            case 1: userMenu(); break;
            case 2: resourceMenu(); break;
            case 3: borrowingMenu(); break;
            case 4: dataMenu(); break;
            default: cout << "没有这个选项。" << endl;
            }
        }
    // readInt/readText 在输入结束时抛出的异常走到这里，尝试保存后退出。
    } catch (const runtime_error&) {
        cout << (saveData() ? "\n输入结束，数据已保存。" : "\n输入结束，但数据保存失败。") << endl;
    }
    return 0;
}

// 演示独立的 Library：添加三个派生资源 → 通过基类指针显示 → 借阅 → 全部归还。
// 示例数据只留在 demo 对象中，对象销毁时由容器和智能指针自动释放。
void ConsoleApp::runDemo() {
    Library demo;
    demo.addUser("s001", "张三", 5);
    demo.addBook("978-7-111-42190-5", "C++程序设计", "Bjarne", "机械工业出版社", 3);
    demo.addMagazine("计算机学报", "0254-4164", "2026年第10期", "科学出版社", 2);
    demo.addElectronicResource("C++电子教程", "https://example.com/cpp", "PDF", 2);

    cout << "===== 多态资源显示 =====" << endl;
    for (const auto& resource : demo.getResources()) resource->display(cout);
    for (int id = 1; id <= 3; ++id) demo.borrowResource(1, id);
    for (const auto& record : demo.getRecords()) record.display(cout);
    for (int id = 1; id <= 3; ++id) demo.returnResource(id);
    cout << "===== 全部归还后 =====" << endl;
    for (const auto& resource : demo.getResources()) resource->display(cout);

}
