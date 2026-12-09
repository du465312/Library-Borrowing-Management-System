/*
 * 借阅记录类：用用户 ID 与资源 ID 关联一次借阅，保存日期和归还状态。
 * 同一资源可以被多次借阅，每次都生成独立记录 ID。
 */
#ifndef BORROWRECORD_H
#define BORROWRECORD_H

#include <iosfwd>
#include <string>
class BorrowRecord {
private:
    // 记录自身编号：归还操作使用它，准确定位某一次借阅。
    int id;
    // 保存关联对象的编号，不持有 User 或 Resource 指针，便于写入文件。
    int userId;
    int resourceId;
    // 日期采用 YYYY-MM-DD 字符串；dueDate 是应还日期，returnDate 是实际归还日期。
    std::string borrowDate;
    std::string dueDate;
    std::string returnDate;
    // true 表示已归还，false 表示仍在借阅中。
    bool returned;

public:
    BorrowRecord();
    BorrowRecord(int id, int userId, int resourceId,
                 const std::string& borrowDate, const std::string& dueDate);

    int getId() const;
    int getUserId() const;
    int getResourceId() const;
    std::string getBorrowDate() const;
    std::string getDueDate() const;
    std::string getReturnDate() const;
    bool isReturned() const;

    // 设置归还日期时同时把 returned 改为 true，由业务层先检查是否允许归还。
    void setReturnDate(const std::string& returnDate);

    void display(std::ostream& output) const;
};

#endif
