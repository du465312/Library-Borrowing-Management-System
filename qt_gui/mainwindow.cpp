#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "LibraryStorage.h"
#include "Book.h"
#include <climits>
#include <initializer_list>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
// 业务层用 UTF-8 std::string，界面用 QString；以下函数负责两种字符串间转换。
QString qtext(const std::string& value) { return QString::fromUtf8(value.c_str()); }
std::string text(const QString& value) { return value.toUtf8().toStdString(); }
std::string path(const QString& value) { return QFile::encodeName(value).toStdString(); }
// 与控制台类似，把同一套 LibraryStatus 转换为界面中文消息。
QString libraryMessage(LibraryStatus status) {
    switch (status) {
    case LibraryStatus::Success: return "操作成功";
    case LibraryStatus::InvalidInput: return "输入无效";
    case LibraryStatus::NotFound: return "用户、资源或借阅记录不存在";
    case LibraryStatus::Unavailable: return "资源已全部借出";
    case LibraryStatus::BorrowLimitReached: return "已达到借阅上限";
    case LibraryStatus::ResourceInUse: return "资源尚未全部归还";
    case LibraryStatus::AlreadyReturned: return "该记录已经归还";
    case LibraryStatus::InvalidState: return "数据状态异常";
    }
    return "未知错误";
}
// 统一配置表格：整行单选、禁止直接改单元格、交替底色。
// 禁止编辑是为了让修改经过业务接口校验，避免表格与内存数据脱节。
QTableWidget* makeTable(const QStringList& headers, QWidget* parent) {
    QTableWidget* table = new QTableWidget(parent);
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    return table;
}
// 统一设置列宽，指定列可随窗口宽度拉伸。
void tableWidths(QTableWidget* table, std::initializer_list<int> widths, int stretchColumn) {
    int col = 0;
    for (int width : widths) table->setColumnWidth(col++, width);
    if (stretchColumn >= 0)
        table->horizontalHeader()->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
}
// 创建表格项后交给 QTableWidget 管理，不需调用方手动释放。
void cell(QTableWidget* table, int row, int col, const QString& value) {
    table->setItem(row, col, new QTableWidgetItem(value));
}
// 创建按钮并加入布局，parent 指定 Qt 父对象用于管理生命周期。
QPushButton* button(const QString& title, QBoxLayout* layout, QWidget* parent) {
    QPushButton* result = new QPushButton(title, parent);
    layout->addWidget(result);
    return result;
}
}

// 主窗口初始化顺序：装载 ui 布局 → 创建业务控件 → 连接事件 → 读文件 → 刷新表格。
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), dataDir(QDir::currentPath()) {
    // setupUi 来自 uic 生成的 ui_mainwindow.h，将 .ui 中的布局和控件创建出来。
    ui->setupUi(this);
    ui->titleLabel->setStyleSheet("font-size: 23px; font-weight: 600; color: #16324f; padding: 8px;");
    setStyleSheet("QMainWindow { background: #f6f8fb; } QTableWidget { background: white; } "
                  "QPushButton { padding: 6px 12px; } QTabWidget::pane { border: 1px solid #d9e0e8; }");
    buildLibraryTab();
    QMenu* fileMenu = menuBar()->addMenu("文件");
    QAction* chooseDir = fileMenu->addAction("选择数据目录...");
    // connect 连接信号和处理函数；[this] 使 lambda 可以访问当前窗口成员。
    // 切换目录时先清空业务对象，再尝试读取新目录；因此切换前应确保修改已保存。
    connect(chooseDir, &QAction::triggered, this, [this]() {
        const QString folder = QFileDialog::getExistingDirectory(this, "选择数据目录", dataDir);
        if (folder.isEmpty()) return;
        dataDir = folder;
        library = Library();
        loadData();
        refreshLibrary();
    });
    loadData();
    refreshLibrary();
}

// 释放 Ui 包装对象；以窗口为父对象的控件由 Qt 父子机制自动销毁。
MainWindow::~MainWindow() { delete ui; }

// 读取选定目录中的文件，已存在但读取失败时提示；缺失文件则维持当前数据。
void MainWindow::loadData() {
    const QString libraryFile = QDir(dataDir).filePath("library_data.txt");
    const bool loaded = LibraryStorage::load(library, path(libraryFile));
    if (QFileInfo::exists(libraryFile) && !loaded)
        QMessageBox::warning(this, "读取失败", "数据文件存在，但格式错误或无法读取。请检查数据目录。");
    statusBar()->showMessage("数据目录：" + dataDir, 0);
}

// 把内存模型交给存储层写文件；Qt 操作成功后会调用这里保存。
bool MainWindow::saveData() {
    const bool saved = LibraryStorage::save(library, path(QDir(dataDir).filePath("library_data.txt")));
    if (!saved) QMessageBox::warning(this, "保存失败", "数据文件无法写入，请检查数据目录权限。");
    else statusBar()->showMessage("数据已保存到 " + dataDir, 5000);
    return saved;
}

// 创建资源表、用户表和记录表，并把各按钮连接到业务处理函数。
void MainWindow::buildLibraryTab() {
    QVBoxLayout* layout = new QVBoxLayout(ui->libraryTab);
    QLabel* resourcesTitle = new QLabel("馆藏资源", ui->libraryTab);
    layout->addWidget(resourcesTitle);
    resourceTable = makeTable({"资源ID", "类型", "名称", "可借", "总量", "说明"}, ui->libraryTab);
    tableWidths(resourceTable, {90, 100, 200, 90, 90, 300}, 5);
    layout->addWidget(resourceTable, 3);
    QHBoxLayout* resourceActions = new QHBoxLayout;
    QPushButton* add = button("添加资源", resourceActions, ui->libraryTab);
    QPushButton* change = button("调整总量", resourceActions, ui->libraryTab);
    QPushButton* remove = button("删除资源", resourceActions, ui->libraryTab);
    resourceActions->addStretch();
    layout->addLayout(resourceActions);

    QHBoxLayout* lower = new QHBoxLayout;
    QVBoxLayout* users = new QVBoxLayout;
    users->addWidget(new QLabel("借阅用户", ui->libraryTab));
    userTable = makeTable({"用户ID", "学号/工号", "姓名", "身份", "借阅上限"}, ui->libraryTab);
    tableWidths(userTable, {65, 110, 90, 65, 80}, -1);
    users->addWidget(userTable, 1);
    QHBoxLayout* userActions = new QHBoxLayout;
    QPushButton* addUserButton = button("添加借阅人", userActions, ui->libraryTab);
    QPushButton* editUserButton = button("修改选中", userActions, ui->libraryTab);
    users->addLayout(userActions);
    lower->addLayout(users, 2);

    QVBoxLayout* records = new QVBoxLayout;
    records->addWidget(new QLabel("借阅记录", ui->libraryTab));
    borrowTable = makeTable({"记录ID", "用户ID", "资源ID", "借阅日期", "应还日期", "状态"}, ui->libraryTab);
    tableWidths(borrowTable, {80, 80, 80, 125, 125, 180}, 5);
    records->addWidget(borrowTable, 2);
    QHBoxLayout* borrowActions = new QHBoxLayout;
    QPushButton* borrow = button("借阅", borrowActions, ui->libraryTab);
    QPushButton* giveBack = button("归还选中记录", borrowActions, ui->libraryTab);
    borrowActions->addStretch();
    records->addLayout(borrowActions);
    lower->addLayout(records, 3);
    layout->addLayout(lower, 2);

    // 点击按钮发出 clicked 信号，lambda 再调用窗口成员函数。
    connect(add, &QPushButton::clicked, this, [this]() { addResource(); });
    connect(change, &QPushButton::clicked, this, [this]() { changeResourceStock(); });
    connect(remove, &QPushButton::clicked, this, [this]() {
        const int id = selectedResourceId();
        if (id <= 0) return;
        if (QMessageBox::question(this, "确认删除", "确定删除选中的馆藏资源？") != QMessageBox::Yes) return;
        const LibraryStatus status = library.removeResource(id);
        if (status != LibraryStatus::Success) QMessageBox::warning(this, "删除失败", libraryMessage(status));
        else { saveData(); refreshLibrary(); }
    });
    connect(addUserButton, &QPushButton::clicked, this, [this]() { editUser(false); });
    connect(editUserButton, &QPushButton::clicked, this, [this]() { editUser(true); });
    connect(borrow, &QPushButton::clicked, this, [this]() { borrowResource(); });
    connect(giveBack, &QPushButton::clicked, this, [this]() { returnResource(); });
}

// 从表格第 0 列取资源 ID；未选中时提示，返回 0 表示本次操作取消。
int MainWindow::selectedResourceId() const {
    const int row = resourceTable->currentRow();
    if (row < 0 || !resourceTable->item(row, 0)) {
        QMessageBox::information(const_cast<MainWindow*>(this), "提示", "请先选择一行馆藏资源。");
        return 0;
    }
    return resourceTable->item(row, 0)->text().toInt();
}

// 查询当前选中用户，修改用户时需要；不是重新生成用户编号。
int MainWindow::selectedUserId() const {
    const int row = userTable->currentRow();
    if (row < 0 || !userTable->item(row, 0)) {
        QMessageBox::information(const_cast<MainWindow*>(this), "提示", "请先选择一位借阅人。");
        return 0;
    }
    return userTable->item(row, 0)->text().toInt();
}

// 归还依靠记录 ID，以区分同一资源的多次借阅。
int MainWindow::selectedRecordId() const {
    const int row = borrowTable->currentRow();
    if (row < 0 || !borrowTable->item(row, 0)) {
        QMessageBox::information(const_cast<MainWindow*>(this), "提示", "请先选择一条借阅记录。");
        return 0;
    }
    return borrowTable->item(row, 0)->text().toInt();
}

// 从 Library 重新填充三个表格；表格显示值不会反向改变模型。
void MainWindow::refreshLibrary() {
    resourceTable->setRowCount(0);
    for (const auto& resource : library.getResources()) {
        const int row = resourceTable->rowCount();
        resourceTable->insertRow(row);
        cell(resourceTable, row, 0, QString::number(resource->getId()));
        cell(resourceTable, row, 1, qtext(resource->getType()));
        cell(resourceTable, row, 2, qtext(resource->getTitle()));
        cell(resourceTable, row, 3, resource->hasUnlimitedCopies() ? "不限" : QString::number(resource->getAvailableCopies()));
        cell(resourceTable, row, 4, resource->hasUnlimitedCopies() ? "不限" : QString::number(resource->getTotalCopies()));
        QString detail;
        // 基类没有 ISBN 和作者接口，所以安全转换成 Book 后再读图书专有字段。
        if (const Book* book = dynamic_cast<const Book*>(resource.get())) {
            detail = "ISBN " + qtext(book->getIsbn()) + " / " + qtext(book->getAuthor());
        }
        cell(resourceTable, row, 5, detail);
    }
    userTable->setRowCount(0);
    for (const User& user : library.getUsers()) {
        const int row = userTable->rowCount();
        userTable->insertRow(row);
        cell(userTable, row, 0, QString::number(user.getId()));
        cell(userTable, row, 1, qtext(user.getUsername()));
        cell(userTable, row, 2, qtext(user.getName()));
        cell(userTable, row, 3, QString::fromUtf8(User::roleName(user.getRole())));
        cell(userTable, row, 4, QString::number(user.getMaxBorrow()));
    }
    borrowTable->setRowCount(0);
    for (const BorrowRecord& record : library.getRecords()) {
        const int row = borrowTable->rowCount();
        borrowTable->insertRow(row);
        cell(borrowTable, row, 0, QString::number(record.getId()));
        cell(borrowTable, row, 1, QString::number(record.getUserId()));
        cell(borrowTable, row, 2, QString::number(record.getResourceId()));
        cell(borrowTable, row, 3, qtext(record.getBorrowDate()));
        cell(borrowTable, row, 4, qtext(record.getDueDate()));
        cell(borrowTable, row, 5, record.isReturned() ? "已归还 " + qtext(record.getReturnDate()) : "借阅中");
    }
}

// 添加与修改共用一个表单；修改时学号/工号只读，姓名、身份、上限可编辑。
void MainWindow::editUser(bool editing) {
    const int id = editing ? selectedUserId() : 0;
    if (editing && id <= 0) return;
    const User* current = editing ? library.findUser(id) : nullptr;
    if (editing && !current) return;

    QDialog dialog(this);
    dialog.setWindowTitle(editing ? "修改借阅人" : "添加借阅人");
    QFormLayout* form = new QFormLayout(&dialog);
    QLineEdit* username = new QLineEdit(&dialog);
    QLineEdit* name = new QLineEdit(&dialog);
    QComboBox* role = new QComboBox(&dialog);
    role->addItems({"学生", "教师"});
    QSpinBox* limit = new QSpinBox(&dialog);
    limit->setRange(1, INT_MAX);
    limit->setValue(User::defaultBorrowLimit(UserRole::Student));
    if (current) {
        username->setText(qtext(current->getUsername()));
        username->setReadOnly(true);
        name->setText(qtext(current->getName()));
        role->setCurrentIndex(current->getRole() == UserRole::Teacher ? 1 : 0);
        limit->setValue(current->getMaxBorrow());
    }
    // 身份改变时，把输入框的上限更新为该身份默认值，用户仍可继续手动调整。
    connect(role, QOverload<int>::of(&QComboBox::currentIndexChanged), &dialog,
            [limit](int index) { limit->setValue(User::defaultBorrowLimit(index == 1 ? UserRole::Teacher : UserRole::Student)); });
    form->addRow("学号/工号：", username);
    form->addRow("姓名：", name);
    form->addRow("身份：", role);
    form->addRow("借阅上限：", limit);
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;

    const UserRole selectedRole = role->currentIndex() == 1 ? UserRole::Teacher : UserRole::Student;
    const LibraryStatus status = editing
        ? library.updateUser(id, text(name->text().trimmed()), selectedRole, limit->value())
        : library.addUser(text(username->text().trimmed()), text(name->text().trimmed()),
                          limit->value(), selectedRole);
    if (status != LibraryStatus::Success) QMessageBox::warning(this, editing ? "修改失败" : "添加失败", libraryMessage(status));
    else { saveData(); refreshLibrary(); }
}

// 按所选资源类型逐项输入；任何输入框取消都会结束本次操作。
void MainWindow::addResource() {
    bool ok = false;
    const QStringList types = {"普通图书", "杂志", "电子资源"};
    const QString type = QInputDialog::getItem(this, "添加资源", "资源类型：", types, 0, false, &ok);
    if (!ok) return;
    const QString title = QInputDialog::getText(this, "添加资源", "名称：", QLineEdit::Normal, "", &ok).trimmed();
    if (!ok) return;
    int count = 1; // 电子资源不要求输入库存，兼容保存格式使用占位值。
    if (type != "电子资源") {
        count = QInputDialog::getInt(this, "添加资源", "馆藏数量：", 1, 1, INT_MAX, 1, &ok);
        if (!ok) return;
    }
    LibraryStatus status = LibraryStatus::InvalidInput;
    if (type == "普通图书") {
        const QString isbn = QInputDialog::getText(this, "添加图书", "ISBN：", QLineEdit::Normal, "", &ok).trimmed();
        if (!ok) return;
        const QString author = QInputDialog::getText(this, "添加图书", "作者：", QLineEdit::Normal, "", &ok).trimmed();
        if (!ok) return;
        const QString publisher = QInputDialog::getText(this, "添加图书", "出版社：", QLineEdit::Normal, "", &ok).trimmed();
        if (!ok) return;
        status = library.addBook(text(isbn), text(title), text(author), text(publisher), count);
    } else if (type == "杂志") {
        const QString issn = QInputDialog::getText(this, "添加杂志", "ISSN：", QLineEdit::Normal, "", &ok).trimmed();
        if (!ok) return;
        const QString issue = QInputDialog::getText(this, "添加杂志", "期号：", QLineEdit::Normal, "", &ok).trimmed();
        if (!ok) return;
        const QString publisher = QInputDialog::getText(this, "添加杂志", "出版社：", QLineEdit::Normal, "", &ok).trimmed();
        if (!ok) return;
        status = library.addMagazine(text(title), text(issn), text(issue), text(publisher), count);
    } else {
        const QString url = QInputDialog::getText(this, "添加电子资源", "访问地址：", QLineEdit::Normal, "", &ok).trimmed();
        if (!ok) return;
        const QString format = QInputDialog::getText(this, "添加电子资源", "文件格式：", QLineEdit::Normal, "", &ok).trimmed();
        if (!ok) return;
        status = library.addElectronicResource(text(title), text(url), text(format), count);
    }
    if (status != LibraryStatus::Success) QMessageBox::warning(this, "添加失败", libraryMessage(status));
    else { saveData(); refreshLibrary(); }
}

// 允许输入正负变化量，最终仍由 Library 和 Resource 共同校验库存边界。
void MainWindow::changeResourceStock() {
    const int id = selectedResourceId();
    if (id <= 0) return;
    bool ok = false;
    const int change = QInputDialog::getInt(this, "调整馆藏总量", "变化量（正数增加，负数减少）：",
                                            1, -INT_MAX, INT_MAX, 1, &ok);
    if (!ok) return;
    const LibraryStatus status = library.changeResourceCopies(id, change);
    if (status != LibraryStatus::Success) QMessageBox::warning(this, "调整失败", libraryMessage(status));
    else { saveData(); refreshLibrary(); }
}

// 优先使用已选中的用户与资源；没有选择时弹出 ID 输入框。
void MainWindow::borrowResource() {
    bool ok = false;
    const int selectedUser = userTable->currentRow() >= 0 && userTable->item(userTable->currentRow(), 0)
        ? userTable->item(userTable->currentRow(), 0)->text().toInt() : 0;
    const int selectedResource = resourceTable->currentRow() >= 0 && resourceTable->item(resourceTable->currentRow(), 0)
        ? resourceTable->item(resourceTable->currentRow(), 0)->text().toInt() : 0;
    const int userId = selectedUser > 0 ? selectedUser
        : QInputDialog::getInt(this, "借阅资源", "用户ID：", 1, 1, INT_MAX, 1, &ok);
    if (selectedUser <= 0 && !ok) return;
    const int resourceId = selectedResource > 0 ? selectedResource
        : QInputDialog::getInt(this, "借阅资源", "资源ID：", 1, 1, INT_MAX, 1, &ok);
    if (selectedResource <= 0 && !ok) return;
    const LibraryStatus status = library.borrowResource(userId, resourceId);
    if (status != LibraryStatus::Success) QMessageBox::warning(this, "借阅失败", libraryMessage(status));
    else { saveData(); refreshLibrary(); }
}

// 取选中记录调用业务归还，成功后保存并刷新，失败时展示具体原因。
void MainWindow::returnResource() {
    const int id = selectedRecordId();
    if (id <= 0) return;
    const LibraryStatus status = library.returnResource(id);
    if (status != LibraryStatus::Success) QMessageBox::warning(this, "归还失败", libraryMessage(status));
    else { saveData(); refreshLibrary(); }
}
