#ifndef QT_MAINWINDOW_H
#define QT_MAINWINDOW_H

#include "Library.h"
#include <QMainWindow>
#include <QString>

class QTableWidget;
// Ui::MainWindow 来自 .ui 文件经 uic 生成的头文件，无需手写生成结果。
namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow {
    // 界面包装对象在构造函数中创建、析构中删除；Qt 子控件由父对象负责释放。
    Ui::MainWindow* ui;
    Library library;
    // 数据目录决定 library_data.txt 的位置，默认是程序启动时的工作目录。
    QString dataDir;
    QTableWidget* resourceTable = nullptr;
    QTableWidget* userTable = nullptr;
    QTableWidget* borrowTable = nullptr;

    void buildLibraryTab();
    // 刷新只重建表格显示，真正的用户、资源和记录仍存放在 library 中。
    void refreshLibrary();
    void loadData();
    bool saveData();
    int selectedUserId() const;
    int selectedResourceId() const;
    int selectedRecordId() const;
    // editing 为 false 时添加，为 true 时修改，复用同一个输入表单。
    void editUser(bool editing);
    void addResource();
    void changeResourceStock();
    void borrowResource();
    void returnResource();

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();
};

#endif
