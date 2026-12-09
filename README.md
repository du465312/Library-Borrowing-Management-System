# 图书馆借阅管理系统

基于 C++11，提供控制台和 Qt5 图形界面。项目只围绕图书馆借阅，保留继承、多态、模板、vector 和文件读写等课程知识点。

## 四类功能

| 分类 | 功能 | 主要负责类 |
|---|---|---|
| 用户管理 | 添加、查看、修改学生和教师，设置借阅上限 | User、Library |
| 资源管理 | 添加和查看图书、杂志、电子资源，调整数量，删除资源 | Resource 及派生类、Library |
| 借阅归还 | 借阅、归还、查看记录，检查库存和上限 | BorrowRecord、Library |
| 数据管理 | 保存和加载用户、资源、记录 | LibraryStorage |

控制台主菜单对应这四类功能，每个子菜单输入 0 返回。Qt 界面在一个借阅页面显示资源、用户和记录，每次成功修改后保存。

## 代码按职责理解

```text
main.cpp / qt_gui/main.cpp           程序入口
    ConsoleApp / MainWindow          界面：收集输入，显示结果
        Library                      业务：检查规则，组织操作
            User                     用户
            Resource                 资源抽象基类
                Book                 普通图书
                Magazine             杂志
                ElectronicResource   电子资源
            BorrowRecord             借阅记录
        LibraryStorage               存储：文件保存和恢复
        CollectionUtils.h            工具：模板查找和删除
```

学生默认最多借 5 本，教师 10 本，可自定义；降低上限不能低于当前未归还数量。借期固定 14 天。资源未全部归还时不能删除，减少总量不能低于已借出数量，不能重复归还。

三类资源使用 `vector<unique_ptr<Resource>>` 保存，用户和记录使用值对象 `vector`。`Resource` 的纯虚函数 `getType()` 使它成为抽象类，虚函数 `display()` 展示多态，虚析构函数保证通过基类指针正确销毁派生对象。

## 编译和测试

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
.\build\library_app.exe
```

内存演示（不读写数据文件）：

```powershell
.\build\library_app.exe --demo
```

运行时在当前工作目录读取 `library_data.txt`。控制台正常退出或输入结束时保存，也可手动保存。加载失败不会替换当前内存数据。当前格式为 `LIBRARY_DATA_V2`，兼容旧版 V1，加载时根据未归还记录重建可借数量。

Qt 工程为 `qt_gui/LibraryManagement.pro`，使用 Qt5 Widgets。当前机器可在 Qt Creator 打开 `D:\qt\LibraryCore\qt_gui\LibraryManagement.pro`，该 ASCII 路径指向项目，避免旧版 qmake 对中文路径的兼容问题。构建目录为 `D:\qt\build-LibraryManagement`。

## 答辩准备

见 [答辩速查.md](答辩速查.md)。现有 `tests/experiment456_tests.cpp` 验证继承、多态、资源增删、借还边界、用户修改、文件往返以及旧文件兼容。

本次精简移除了销售、补货、库存预警和销售报表。已有销售数据文件不会被借阅程序读取或修改。

电子资源不限库存，添加时无需输入数量，界面显示“不限”。仍受用户总借阅上限约束，仍需归还记录；有未还记录时不能删除。旧文件的电子资源数量字段保留兼容，不再影响能否借阅。
