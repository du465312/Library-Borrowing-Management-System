/*
 * 核心业务类：统一管理用户、资源、借阅记录和递增编号。
 * 界面负责输入输出，Library 负责业务规则，存储类负责文件读写。
 */
#ifndef LIBRARY_H
#define LIBRARY_H

#include "User.h"
#include "Resource.h"
#include "BorrowRecord.h"
#include <memory>
#include <vector>
#include <string>
// 前置声明：这里仅需知道类名；存储类的完整实现可以放到另一文件。
class LibraryStorage;

// 业务结果枚举：成功或失败原因交给界面解释，避免业务与 cout/Qt 绑定。
enum class LibraryStatus {
    Success, // 操作成功
    InvalidInput, // 输入或数量不符合规则
    NotFound, // 用户、资源或记录不存在
    Unavailable, // 没有可借库存
    BorrowLimitReached, // 达到当前用户借阅上限
    ResourceInUse, // 资源还有未归还借阅
    AlreadyReturned, // 该记录已归还
    InvalidState // 日期或关联数据等状态异常
};

class Library {
private:
    // 值对象容器：vector 自动扩容并管理 User 对象的生命周期。
    std::vector<User> users;
    // 多态容器：基类智能指针可拥有 Book、Magazine、ElectronicResource。
    // 避免按基类值保存时的对象切片；unique_ptr 是独占所有权，不可复制。
    std::vector<std::unique_ptr<Resource>> resources;
    // 保留历史记录，归还后只改状态，不删除记录。
    std::vector<BorrowRecord> records;

    // 三个计数器分别分配用户、资源和记录 ID；删除资源后不复用旧 ID。
    int nextUserId;
    int nextResourceId;
    int nextRecordId;

    // 友元允许存储类访问私有容器和计数器，保存或恢复完整状态。
    // 其他调用方仍通过 Library 的公开接口访问。
    friend class LibraryStorage;

public:
    Library();

    // const string& 避免不必要的字符串复制；默认参数允许调用方省略上限和身份。
    LibraryStatus addUser(const std::string& username, const std::string& name, int maxBorrow = 5,
                          UserRole role = UserRole::Student);
    // 函数重载：按身份自动选择默认上限，内部复用上面的添加函数。
    LibraryStatus addUser(const std::string& username, const std::string& name, UserRole role);
    LibraryStatus updateUser(int userId, const std::string& name, UserRole role, int maxBorrow);
    // 返回非拥有指针，未找到返回 nullptr；不要 delete，也不要跨容器增删长期保存此指针。
    User* findUser(int userId);
    // const 重载供只读 Library 调用，返回的用户不允许通过该指针修改。
    const User* findUser(int userId) const;
    int getUserCount() const;
    // 返回容器的只读引用，避免复制整个 vector。
    const std::vector<User>& getUsers() const;

    // 三种添加接口分别创建三个派生类，统一放入 resources。
    LibraryStatus addBook(const std::string& isbn, const std::string& title,
                          const std::string& author, const std::string& publisher,
                          int totalCopies = 1);
    LibraryStatus addMagazine(const std::string& title, const std::string& issn,
                              const std::string& issue, const std::string& publisher,
                              int totalCopies = 1);
    LibraryStatus addElectronicResource(const std::string& title, const std::string& url,
                                        const std::string& format, int licenses = 1);
    Resource* findResource(int resourceId);
    const Resource* findResource(int resourceId) const;
    int getResourceCount() const;
    const std::vector<std::unique_ptr<Resource>>& getResources() const;
    // change > 0 增加总量，change < 0 减少总量，不能影响已借出的数量。
    LibraryStatus changeResourceCopies(int resourceId, int change);
    LibraryStatus removeResource(int resourceId);

    // 借阅按用户 ID 和资源 ID 操作；归还按记录 ID 操作。
    LibraryStatus borrowResource(int userId, int resourceId);
    LibraryStatus returnResource(int recordId);
    int getRecordCount() const;
    const std::vector<BorrowRecord>& getRecords() const;
};

#endif
