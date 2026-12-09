/*
 * 文本持久化实现。文件顺序：版本 → 下一编号 → 用户 → 资源 → 借阅记录。
 * 加载先构建临时容器，通过现有校验后再替换内存；失败时保留原 Library。
 */
#include "LibraryStorage.h"
#include "Book.h"
#include "CollectionUtils.h"
#include "ElectronicResource.h"
#include "Library.h"
#include "Magazine.h"
#include <algorithm>
#include <fstream>
#include <set>
#include <sstream>
#include <vector>
using namespace std;

namespace {

// 字段内的反斜杠、制表符、换行符先转义，防止用户文本破坏文件的分列和分行。
string encode(const string& value) {
    string result;
    for (char ch : value) {
        switch (ch) {
        case '\\': result += "\\\\"; break;
        case '\t': result += "\\t"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        default: result += ch;
        }
    }
    return result;
}

// 按制表符拆分一行，同时还原转义字符，是 encode 的配套解码过程。
// escaped 标记上一个字符是否是反斜杠。
vector<string> split(const string& line) {
    vector<string> fields;
    string current;
    bool escaped = false;
    for (char ch : line) {
        if (escaped) {
            if (ch == 't') current += '\t';
            else if (ch == 'n') current += '\n';
            else if (ch == 'r') current += '\r';
            else current += ch;
            escaped = false;
        } else if (ch == '\\') {
            escaped = true;
        } else if (ch == '\t') {
            fields.push_back(current);
            current.clear();
        } else {
            current += ch;
        }
    }
    if (escaped) current += '\\';
    fields.push_back(current);
    return fields;
}

// 用字符串流转整数，额外读取一个字符，以拒绝 12abc 这类只前半段有效的内容。
bool toInt(const string& text, int& value) {
    istringstream input(text);
    char extra;
    return (input >> value) && !(input >> extra);
}

// 读取 USERS/RESOURCES/RECORDS 的节标题和数量，后续按数量读取记录。
bool readSection(ifstream& input, const string& name, size_t& count) {
    string line;
    if (!getline(input, line)) return false;
    const vector<string> fields = split(line);
    int value = 0;
    if (fields.size() != 2 || fields[0] != name || !toInt(fields[1], value) || value < 0) {
        return false;
    }
    count = static_cast<size_t>(value);
    return true;
}

} // namespace

// 保存流程：打开文件 → 写版本与计数器 → 写用户 → 写不同资源 → 写记录。
// ios::trunc 会覆盖旧内容；这不是临时文件加原子替换式保存。
bool LibraryStorage::save(const Library& library, const string& filename) {
    ofstream output(filename.c_str(), ios::out | ios::trunc);
    if (!output) return false;

    // 文件头用于识别格式；V2 增加用户身份字段，计数器用于恢复后继续分配编号。
    output << "LIBRARY_DATA_V2\n";
    output << "COUNTERS\t" << library.nextUserId << '\t'
           << library.nextResourceId << '\t' << library.nextRecordId << '\n';

    // 每个用户占一行，文本字段先编码，身份用 STUDENT/TEACHER 标记。
    output << "USERS\t" << library.users.size() << '\n';
    for (const auto& user : library.users) {
        output << "U\t" << user.getId() << '\t' << encode(user.getUsername()) << '\t'
               << encode(user.getName()) << '\t' << user.getMaxBorrow() << '\t'
               << User::roleCode(user.getRole()) << '\n';
    }

    // 资源保存公共字段和实际类型；可借数量不单独保存，而由未还记录重建。
    output << "RESOURCES\t" << library.resources.size() << '\n';
    for (const auto& resource : library.resources) {
        output << resource->getType() << '\t' << resource->getId() << '\t'
               << encode(resource->getTitle()) << '\t' << resource->getTotalCopies();

        // dynamic_cast 安全识别实际派生类型；转换失败返回 nullptr。
        // 基类有虚函数，支持这里的运行时类型识别，成功后才能读取派生类特有字段。
        if (const Book* book = dynamic_cast<const Book*>(resource.get())) {
            output << '\t' << encode(book->getIsbn()) << '\t' << encode(book->getAuthor())
                   << '\t' << encode(book->getPublisher());
        } else if (const Magazine* magazine = dynamic_cast<const Magazine*>(resource.get())) {
            output << '\t' << encode(magazine->getIssn()) << '\t' << encode(magazine->getIssue())
                   << '\t' << encode(magazine->getPublisher());
        } else if (const ElectronicResource* electronic =
                       dynamic_cast<const ElectronicResource*>(resource.get())) {
            output << '\t' << encode(electronic->getUrl()) << '\t' << encode(electronic->getFormat());
        } else {
            return false;
        }
        output << '\n';
    }

    // 保存每次借阅的关联编号、三个日期以及归还标记。
    output << "RECORDS\t" << library.records.size() << '\n';
    for (const auto& record : library.records) {
        output << "R\t" << record.getId() << '\t' << record.getUserId() << '\t'
               << record.getResourceId() << '\t' << encode(record.getBorrowDate()) << '\t'
               << encode(record.getDueDate()) << '\t' << encode(record.getReturnDate())
               << '\t' << (record.isReturned() ? 1 : 0) << '\n';
    }
    return static_cast<bool>(output);
}

// 加载先检查文件版本，再解析到临时数据；中途失败直接返回 false。
bool LibraryStorage::load(Library& library, const string& filename) {
    ifstream input(filename.c_str());
    string line;
    if (!input || !getline(input, line)) return false;
    // 兼容旧 V1：缺少身份字段时按学生恢复，原借阅上限保持不变。
    const bool hasRoles = line == "LIBRARY_DATA_V2";
    if (!hasRoles && line != "LIBRARY_DATA_V1") return false;

    if (!getline(input, line)) return false;
    vector<string> fields = split(line);
    int savedNextUser = 0, savedNextResource = 0, savedNextRecord = 0;
    if (fields.size() != 4 || fields[0] != "COUNTERS" ||
        !toInt(fields[1], savedNextUser) || !toInt(fields[2], savedNextResource) ||
        !toInt(fields[3], savedNextRecord)) return false;

    // 临时容器与原 Library 分离：解析失败时临时数据自动销毁，不替换有效内存数据。
    vector<User> users;
    vector<unique_ptr<Resource>> resources;
    vector<BorrowRecord> records;
    // set 用来检查重复 ID；insert(...).second 为 false 表示编号已存在。
    set<int> userIds, resourceIds, recordIds;
    int maxUserId = 0, maxResourceId = 0, maxRecordId = 0;
    size_t count = 0;

    // 第一节：验证用户字段数量、编号、上限及身份，然后创建 User。
    if (!readSection(input, "USERS", count)) return false;
    for (size_t i = 0; i < count; ++i) {
        if (!getline(input, line)) return false;
        fields = split(line);
        int id = 0, limit = 0;
        if (fields.size() != (hasRoles ? 6u : 5u) || fields[0] != "U" || !toInt(fields[1], id) ||
            !toInt(fields[4], limit) || id <= 0 || limit <= 0 || fields[2].empty() ||
            fields[3].empty() || !userIds.insert(id).second) return false;
        UserRole role = UserRole::Student;
        if (hasRoles && !User::parseRole(fields[5], role)) return false;
        users.emplace_back(id, fields[2], fields[3], limit, role);
        maxUserId = max(maxUserId, id);
    }

    // 第二节：根据类型标记 new 对应派生对象，实现多态资源的反序列化。
    if (!readSection(input, "RESOURCES", count)) return false;
    for (size_t i = 0; i < count; ++i) {
        if (!getline(input, line)) return false;
        fields = split(line);
        int id = 0, total = 0;
        if (fields.size() < 6 || !toInt(fields[1], id) || !toInt(fields[3], total) ||
            id <= 0 || total < 0 || fields[2].empty() || !resourceIds.insert(id).second) return false;

        if (fields[0] == "BOOK" && fields.size() == 7) {
            resources.push_back(unique_ptr<Resource>(
                new Book(id, fields[4], fields[2], fields[5], fields[6], total)));
        } else if (fields[0] == "MAGAZINE" && fields.size() == 7) {
            resources.push_back(unique_ptr<Resource>(
                new Magazine(id, fields[2], fields[4], fields[5], fields[6], total)));
        } else if (fields[0] == "ELECTRONIC" && fields.size() == 6) {
            resources.push_back(unique_ptr<Resource>(
                new ElectronicResource(id, fields[2], fields[4], fields[5], total)));
        } else {
            return false;
        }
        maxResourceId = max(maxResourceId, id);
    }

    // 第三节：恢复借阅记录。已归还资源允许已被删除，但记录对应的用户必须存在。
    if (!readSection(input, "RECORDS", count)) return false;
    for (size_t i = 0; i < count; ++i) {
        if (!getline(input, line)) return false;
        fields = split(line);
        int id = 0, userId = 0, resourceId = 0, returned = 0;
        if (fields.size() != 8 || fields[0] != "R" || !toInt(fields[1], id) ||
            !toInt(fields[2], userId) || !toInt(fields[3], resourceId) ||
            !toInt(fields[7], returned) || id <= 0 || userId <= 0 || resourceId <= 0 ||
            (returned != 0 && returned != 1) || !recordIds.insert(id).second ||
            !CollectionUtils::findById(users, userId)) return false;

        BorrowRecord record(id, userId, resourceId, fields[4], fields[5]);
        if (returned) record.setReturnDate(fields[6]);
        records.push_back(record);
        maxRecordId = max(maxRecordId, id);
    }

    // 重建实体库存：每条未还记录扣一个单位；电子资源的借阅不会扣库存。
    // 未还记录找不到资源，或记录数超过资源库存时，加载失败。
    for (const auto& record : records) {
        if (!record.isReturned()) {
            Resource* resource = CollectionUtils::findById(resources, record.getResourceId());
            if (!resource || !resource->borrow()) return false;
        }
    }

    // 全部现有校验通过后统一替换数据。move 转移容器内容，不复制整批对象；
    // resources 内含不可复制的 unique_ptr，因此需要移动。
    library.users = move(users);
    library.resources = move(resources);
    library.records = move(records);
    // 下一编号取文件计数器与已读最大 ID+1 的较大值，避免正常数据中重复分配已有编号。
    library.nextUserId = max(savedNextUser, maxUserId + 1);
    library.nextResourceId = max(savedNextResource, maxResourceId + 1);
    library.nextRecordId = max(savedNextRecord, maxRecordId + 1);
    return true;
}
