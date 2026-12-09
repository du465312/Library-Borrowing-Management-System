#include "Book.h"
#include "ElectronicResource.h"
#include "Library.h"
#include "LibraryStorage.h"
#include "Magazine.h"
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <type_traits>

// 自定义测试断言：条件不满足就用非零状态退出，CTest 据此判断失败。
void check(bool condition) {
    if (!condition) {
        std::cerr << "Check failed" << std::endl;
        std::exit(1);
    }
}

bool succeeded(LibraryStatus status) {
    return status == LibraryStatus::Success;
}

int main() {
    // 编译期检查：验证继承关系、抽象类和虚析构函数；不满足则无法编译测试。
    static_assert(std::is_base_of<Resource, Book>::value, "Book inherits Resource");
    static_assert(std::is_base_of<Resource, Magazine>::value, "Magazine inherits Resource");
    static_assert(std::is_base_of<Resource, ElectronicResource>::value,
                  "ElectronicResource inherits Resource");
    static_assert(std::is_abstract<Resource>::value, "Resource is abstract");
    static_assert(std::has_virtual_destructor<Resource>::value, "Resource destructor is virtual");

    // 运行期检查：借助基类引用验证虚调用及库存边界。
    Book book(1, "9787111421905", "Book", "Author", "Publisher", 2);
    Resource& base = book;
    check(base.getType() == "BOOK");
    check(base.borrow() && base.getAvailableCopies() == 1);
    check(!base.setTotalCopies(0));
    check(base.returnResource() && !base.returnResource());

    // 业务测试：用户身份、修改上限、三类资源、借还和删除约束。
    Library library;
    check(succeeded(library.addUser("s001", "Student", 1)));
    check(library.findUser(1)->getRole() == UserRole::Student);
    check(succeeded(library.addUser("t001", "Teacher", UserRole::Teacher)));
    check(library.findUser(2)->getRole() == UserRole::Teacher);
    check(library.findUser(2)->getMaxBorrow() == 10);
    check(succeeded(library.updateUser(2, "Teacher Updated", UserRole::Teacher, 12)));
    check(library.findUser(2)->getName() == "Teacher Updated");
    check(library.findUser(2)->getMaxBorrow() == 12);
    check(library.updateUser(2, "", UserRole::Student, 5) == LibraryStatus::InvalidInput);
    check(library.findUser(2)->getRole() == UserRole::Teacher);
    Library limitCheck;
    check(succeeded(limitCheck.addUser("t002", "Borrower", UserRole::Teacher)));
    check(succeeded(limitCheck.addBook("9787111421905", "Limit Check", "Author", "Publisher", 2)));
    check(succeeded(limitCheck.borrowResource(1, 1)));
    check(succeeded(limitCheck.borrowResource(1, 1)));
    check(limitCheck.updateUser(1, "Borrower", UserRole::Student, 1) == LibraryStatus::InvalidInput);
    check(limitCheck.findUser(1)->getRole() == UserRole::Teacher);
    check(succeeded(library.addBook("9787111421905", "Book", "Author", "Publisher", 2)));
    check(succeeded(library.addMagazine("Magazine", "0254-4164", "2026-10", "Publisher", 1)));
    check(succeeded(library.addElectronicResource("Tutorial", "https://example.com", "PDF", 1)));
    check(library.addMagazine("Bad", "", "", "", 0) == LibraryStatus::InvalidInput);
    check(library.getResourceCount() == 3);
    check(dynamic_cast<Book*>(library.findResource(1)) != nullptr);
    check(dynamic_cast<Magazine*>(library.findResource(2)) != nullptr);
    check(dynamic_cast<ElectronicResource*>(library.findResource(3)) != nullptr);

    for (int id = 1; id <= 3; ++id) {
        check(succeeded(library.borrowResource(1, id)));
        check(library.borrowResource(1, id == 1 ? 2 : 1) == LibraryStatus::BorrowLimitReached);
        check(library.removeResource(id) == LibraryStatus::ResourceInUse);
        check(library.changeResourceCopies(id, -library.findResource(id)->getTotalCopies()) ==
              LibraryStatus::InvalidInput);
        check(succeeded(library.returnResource(id)));
        check(library.returnResource(id) == LibraryStatus::AlreadyReturned);
    }

    check(library.borrowResource(999, 1) == LibraryStatus::NotFound);
    check(library.returnResource(999) == LibraryStatus::NotFound);
    check(succeeded(library.changeResourceCopies(1, 3)));
    check(library.findResource(1)->getTotalCopies() == 5);
    check(library.changeResourceCopies(1, INT_MAX) == LibraryStatus::InvalidInput);
    check(succeeded(library.changeResourceCopies(1, -5)));
    check(library.borrowResource(1, 1) == LibraryStatus::Unavailable);
    check(succeeded(library.changeResourceCopies(1, 1)));
    check(succeeded(library.borrowResource(1, 1)));
    check(succeeded(library.returnResource(4)));

    std::ostringstream output;
    for (const auto& resource : library.getResources()) resource->display(output);
    check(output.str().find("ISBN") != std::string::npos);
    check(output.str().find("ISSN") != std::string::npos);
    check(output.str().find("PDF") != std::string::npos);

    for (int id = 1; id <= 3; ++id) check(succeeded(library.removeResource(id)));
    check(library.getResourceCount() == 0 && library.getRecordCount() == 4);
    check(succeeded(library.addBook("9787111421905", "New", "Author", "Publisher", 1)));
    check(library.findResource(4) != nullptr && library.findResource(1) == nullptr);

    // 文件往返测试：把数据写入独立测试文件，再加载到另一个 Library 比较。
    const char* dataFile = "experiment456_test_data.txt";
    Library stored;
    check(succeeded(stored.addUser("s\\001", "张\t三", 3)));
    check(succeeded(stored.addUser("t001", "李老师", UserRole::Teacher)));
    check(succeeded(stored.addBook("9787111421905", "C++程序设计", "Bjarne", "机械工业出版社", 2)));
    check(succeeded(stored.addMagazine("计算机学报", "0254-4164", "2026-10", "科学出版社", 1)));
    check(succeeded(stored.addElectronicResource("电子教程", "https://example.com/cpp", "PDF", 2)));
    check(succeeded(stored.borrowResource(1, 1)));
    check(succeeded(stored.borrowResource(1, 2)));
    check(succeeded(stored.returnResource(1)));
    check(LibraryStorage::save(stored, dataFile));

    Library restored;
    check(LibraryStorage::load(restored, dataFile));
    check(restored.getUserCount() == 2 && restored.getResourceCount() == 3);
    check(restored.getRecordCount() == 2);
    check(restored.findUser(1)->getUsername() == "s\\001");
    check(restored.findUser(1)->getName() == "张\t三");
    check(restored.findUser(1)->getRole() == UserRole::Student);
    check(restored.findUser(2)->getRole() == UserRole::Teacher);
    check(restored.findUser(2)->getMaxBorrow() == 10);
    check(restored.findResource(1)->getAvailableCopies() == 2);
    check(restored.findResource(2)->getAvailableCopies() == 0);
    check(succeeded(restored.returnResource(2)));
    check(succeeded(restored.addBook("9787111421905", "Next", "Author", "Publisher", 1)));
    check(restored.findResource(4) != nullptr);

    // 损坏文件测试：确认加载失败后，原内存中的有效资源仍保留。
    std::ofstream corrupt(dataFile, std::ios::trunc);
    corrupt << "not a library file\n";
    corrupt.close();
    check(!LibraryStorage::load(restored, dataFile));
    check(restored.getResourceCount() == 4);

    {
        // 兼容性测试：旧 V1 用户没有身份，加载时按学生处理，保存时升级为 V2。
        std::ofstream legacy(dataFile, std::ios::trunc);
        legacy << "LIBRARY_DATA_V1\nCOUNTERS\t2\t1\t1\nUSERS\t1\n"
               << "U\t1\tlegacy\tLegacy User\t4\nRESOURCES\t0\nRECORDS\t0\n";
    }
    Library oldData;
    check(LibraryStorage::load(oldData, dataFile));
    check(oldData.findUser(1)->getRole() == UserRole::Student);
    check(oldData.findUser(1)->getMaxBorrow() == 4);
    check(LibraryStorage::save(oldData, dataFile));
    {
        std::ifstream upgraded(dataFile);
        std::string header;
        std::getline(upgraded, header);
        check(header == "LIBRARY_DATA_V2");
    }
    {
        std::ofstream badRole(dataFile, std::ios::trunc);
        badRole << "LIBRARY_DATA_V2\nCOUNTERS\t2\t1\t1\nUSERS\t1\n"
                << "U\t1\tlegacy\tLegacy User\t4\tUNKNOWN\nRESOURCES\t0\nRECORDS\t0\n";
    }
    check(!LibraryStorage::load(oldData, dataFile));
    check(oldData.findUser(1)->getRole() == UserRole::Student);
    std::remove(dataFile);

    // 电子资源超出旧库存值仍可借，用户上限仍生效；保存恢复不能丢失记录。
    Library digital;
    check(succeeded(digital.addUser("digital", "Reader", 3)));
    check(succeeded(digital.addElectronicResource("Digital", "https://example.com", "PDF", 1)));
    for (int i = 0; i < 3; ++i) check(succeeded(digital.borrowResource(1, 1)));
    check(digital.borrowResource(1, 1) == LibraryStatus::BorrowLimitReached);
    check(digital.findResource(1)->isAvailable());
    check(digital.findResource(1)->getAvailableCopies() == 1);
    check(digital.removeResource(1) == LibraryStatus::ResourceInUse);
    check(digital.changeResourceCopies(1, 1) == LibraryStatus::InvalidInput);
    check(LibraryStorage::save(digital, dataFile));
    Library digitalRestored;
    check(LibraryStorage::load(digitalRestored, dataFile));
    check(digitalRestored.getRecordCount() == 3);
    check(digitalRestored.findResource(1)->isAvailable());
    for (int id = 1; id <= 3; ++id) check(succeeded(digitalRestored.returnResource(id)));
    check(digitalRestored.returnResource(1) == LibraryStatus::AlreadyReturned);
    check(succeeded(digitalRestored.removeResource(1)));
    std::remove(dataFile);

    std::cout << "All experiments 4-6 checks passed." << std::endl;
}
