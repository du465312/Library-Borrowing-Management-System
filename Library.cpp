/*
 * 借阅业务实现。阅读顺序：添加用户和资源 → 借阅 → 归还 → 库存与删除限制。
 * 核心流程通过 LibraryStatus 返回结果，控制台和 Qt 可复用同一套规则。
 */
#include "Library.h"
#include "Book.h"
#include "CollectionUtils.h"
#include "ElectronicResource.h"
#include "Magazine.h"
#include <cstdio>
#include <ctime>
#include <limits>
using namespace std;

// 匿名命名空间使日期辅助函数只在当前 cpp 内可见，避免与其他文件中的同名函数冲突。
namespace {

// 读取本机时间，转为 YYYY-MM-DD；tm_year 从 1900 起算，tm_mon 从 0 起算。
string currentDate() {
    const time_t now = time(nullptr);
    const tm* local = localtime(&now);
    if (!local) return "";

    char buffer[11];
    sprintf(buffer, "%04d-%02d-%02d",
            1900 + local->tm_year, 1 + local->tm_mon, local->tm_mday);
    return string(buffer);
}

// 把天数加到 tm_mday，再用 mktime 规范化，处理跨月、跨年。
string addDays(const string& date, int days) {
    int year, month, day;
    if (sscanf(date.c_str(), "%d-%d-%d", &year, &month, &day) != 3) return date;

    tm value = {};
    value.tm_year = year - 1900;
    value.tm_mon = month - 1;
    value.tm_mday = day + days;
    mktime(&value);

    char buffer[11];
    sprintf(buffer, "%04d-%02d-%02d",
            1900 + value.tm_year, 1 + value.tm_mon, value.tm_mday);
    return string(buffer);
}

} // namespace

// 成员初始化列表将三个编号计数器从 1 开始。
Library::Library() : nextUserId(1), nextResourceId(1), nextRecordId(1) {}

// 检查必填字段、上限和身份；这里只检查合法性，目前没有检查学号/工号重复。
LibraryStatus Library::addUser(const string& username, const string& name, int maxBorrow,
                               UserRole role) {
    if (username.empty() || name.empty() || maxBorrow <= 0 ||
        (role != UserRole::Student && role != UserRole::Teacher)) return LibraryStatus::InvalidInput;
    // emplace_back 直接在 vector 末尾构造 User；后置 ++ 先用当前 ID，再更新计数器。
    users.emplace_back(nextUserId++, username, name, maxBorrow, role);
    return LibraryStatus::Success;
}

LibraryStatus Library::addUser(const string& username, const string& name, UserRole role) {
    return addUser(username, name, User::defaultBorrowLimit(role), role);
}

// 先检查新数据及当前未还数量，再统一修改，避免降低上限后出现超额状态。
LibraryStatus Library::updateUser(int userId, const string& name, UserRole role, int maxBorrow) {
    User* user = findUser(userId);
    if (!user) return LibraryStatus::NotFound;
    if (name.empty() || maxBorrow <= 0 ||
        (role != UserRole::Student && role != UserRole::Teacher)) return LibraryStatus::InvalidInput;
    // 只统计未归还记录；历史已归还的记录不占用当前借阅额度。
    int activeCount = 0;
    for (const auto& record : records) {
        if (record.getUserId() == userId && !record.isReturned()) ++activeCount;
    }
    if (maxBorrow < activeCount) return LibraryStatus::InvalidInput;
    user->setName(name);
    user->setRole(role);
    user->setMaxBorrow(maxBorrow);
    return LibraryStatus::Success;
}

// 借助函数模板完成顺序查找，时间复杂度 O(n)。返回指针由容器管理，不转移所有权。
User* Library::findUser(int userId) {
    return CollectionUtils::findById(users, userId);
}

const User* Library::findUser(int userId) const {
    return CollectionUtils::findById(users, userId);
}

int Library::getUserCount() const { return static_cast<int>(users.size()); }

const vector<User>& Library::getUsers() const { return users; }

LibraryStatus Library::addBook(const string& isbn, const string& title,
                               const string& author, const string& publisher,
                               int totalCopies) {
    if (title.empty() || author.empty() || publisher.empty() || totalCopies <= 0 ||
        !Book::isValidIsbn(isbn)) {
        return LibraryStatus::InvalidInput;
    }
    // 创建实际的 Book 对象，用 Resource 智能指针拥有它，再交给 vector。
    // C++11 没有 std::make_unique，所以这里用 new 后立即放入 unique_ptr。
    resources.push_back(unique_ptr<Resource>(
        new Book(nextResourceId++, isbn, title, author, publisher, totalCopies)));
    return LibraryStatus::Success;
}

// 杂志与图书共用资源容器，但构造的实际对象类型不同。
LibraryStatus Library::addMagazine(const string& title, const string& issn,
                                   const string& issue, const string& publisher,
                                   int totalCopies) {
    if (title.empty() || issn.empty() || issue.empty() || publisher.empty() || totalCopies <= 0) {
        return LibraryStatus::InvalidInput;
    }
    resources.push_back(unique_ptr<Resource>(
        new Magazine(nextResourceId++, title, issn, issue, publisher, totalCopies)));
    return LibraryStatus::Success;
}

// licenses 保留兼容旧接口；电子资源通过虚函数声明不限库存。
LibraryStatus Library::addElectronicResource(const string& title, const string& url,
                                              const string& format, int licenses) {
    if (title.empty() || url.empty() || format.empty() || licenses <= 0) {
        return LibraryStatus::InvalidInput;
    }
    resources.push_back(unique_ptr<Resource>(
        new ElectronicResource(nextResourceId++, title, url, format, licenses)));
    return LibraryStatus::Success;
}

Resource* Library::findResource(int resourceId) {
    return CollectionUtils::findById(resources, resourceId);
}

const Resource* Library::findResource(int resourceId) const {
    return CollectionUtils::findById(resources, resourceId);
}

int Library::getResourceCount() const { return static_cast<int>(resources.size()); }

const vector<unique_ptr<Resource>>& Library::getResources() const { return resources; }

// 调整库存前先算出新总量，再委托 Resource 检查是否小于已借出量。
LibraryStatus Library::changeResourceCopies(int resourceId, int change) {
    Resource* resource = findResource(resourceId);
    if (!resource) return LibraryStatus::NotFound;

    // 先转为 long long 再加，避免 int 加法先溢出；确认范围后才转回 int。
    const long long total = static_cast<long long>(resource->getTotalCopies()) + change;
    if (total > numeric_limits<int>::max() || total < 0 ||
        !resource->setTotalCopies(static_cast<int>(total))) {
        return LibraryStatus::InvalidInput;
    }
    return LibraryStatus::Success;
}

// 不存在该资源的未归还记录时才允许删除；历史记录仍然保留。
LibraryStatus Library::removeResource(int resourceId) {
    Resource* resource = findResource(resourceId);
    if (!resource) return LibraryStatus::NotFound;
    // 不能通过库存判断电子资源是否借出，统一检查未归还记录。
    bool inUse = false;
    for (const auto& record : records) {
        if (record.getResourceId() == resourceId && !record.isReturned()) inUse = true;
    }
    if (inUse) {
        return LibraryStatus::ResourceInUse;
    }
    // 删除容器里的 unique_ptr 会自动释放它拥有的派生资源，无需手动 delete。
    CollectionUtils::eraseById(resources, resourceId);
    return LibraryStatus::Success;
}

// 答辩核心流程：找用户/资源 → 查库存 → 查额度 → 扣库存 → 生成记录。
// 这里只操作内存；控制台退出或手动保存、Qt 操作成功后再由存储层写文件。
LibraryStatus Library::borrowResource(int userId, int resourceId) {
    User* user = findUser(userId);
    Resource* resource = findResource(resourceId);
    // 第一步：有任意编号不存在就结束，不继续操作空指针。
    if (!user || !resource) return LibraryStatus::NotFound;
    // 第二步：检查库存，三种资源通过共同的基类接口完成。
    if (!resource->isAvailable()) return LibraryStatus::Unavailable;

    int activeCount = 0;
    for (const auto& record : records) {
        if (record.getUserId() == userId && !record.isReturned()) ++activeCount;
    }
    // 第三步：检查用户当前未还数量，达到上限时拒绝本次借阅。
    if (activeCount >= user->getMaxBorrow()) return LibraryStatus::BorrowLimitReached;

    // 第四步：取得日期；实体资源扣库存，电子资源不限库存，仍走统一接口。
    const string borrowedOn = currentDate();
    if (borrowedOn.empty() || !resource->borrow()) return LibraryStatus::InvalidState;

    // 第五步：创建独立记录；当前所有资源统一采用 14 天借期。
    records.emplace_back(nextRecordId++, userId, resourceId,
                         borrowedOn, addDays(borrowedOn, 14));
    return LibraryStatus::Success;
}

// 按借阅记录 ID 归还，而不是只按资源 ID；否则无法区分同一资源的多次借阅。
LibraryStatus Library::returnResource(int recordId) {
    BorrowRecord* record = CollectionUtils::findById(records, recordId);
    if (!record) return LibraryStatus::NotFound;
    // 重复归还必须提前阻止，否则可借数量可能被多加一次。
    if (record->isReturned()) return LibraryStatus::AlreadyReturned;

    Resource* resource = findResource(record->getResourceId());
    const string returnedOn = currentDate();
    if (!resource || returnedOn.empty() || !resource->returnResource()) {
        return LibraryStatus::InvalidState;
    }

    // 库存恢复成功后，记录才改为已归还并保存实际日期。
    record->setReturnDate(returnedOn);
    return LibraryStatus::Success;
}

int Library::getRecordCount() const { return static_cast<int>(records.size()); }

const vector<BorrowRecord>& Library::getRecords() const { return records; }
