/*
 * 借阅记录实现：初始为未归还，归还后保存归还日期和状态。
 */
#include "BorrowRecord.h"
#include <ostream>
using namespace std;

BorrowRecord::BorrowRecord()
    : id(0), userId(0), resourceId(0), borrowDate(""), dueDate(""),
      returnDate(""), returned(false) {
}

// 新记录初始未归还，returnDate 留空；dueDate 由 Library 计算后传入。
BorrowRecord::BorrowRecord(int id, int userId, int resourceId,
                           const string& borrowDate, const string& dueDate)
    : id(id), userId(userId), resourceId(resourceId),
      borrowDate(borrowDate), dueDate(dueDate),
      returnDate(""), returned(false) {
}

int BorrowRecord::getId() const { return id; }
int BorrowRecord::getUserId() const { return userId; }
int BorrowRecord::getResourceId() const { return resourceId; }
string BorrowRecord::getBorrowDate() const { return borrowDate; }
string BorrowRecord::getDueDate() const { return dueDate; }
string BorrowRecord::getReturnDate() const { return returnDate; }
bool BorrowRecord::isReturned() const { return returned; }

// 把归还日期与归还标记一同修改，保持记录自身的状态一致。
void BorrowRecord::setReturnDate(const string& returnDate) {
    this->returnDate = returnDate;
    this->returned = true;
}

// 显示用户/资源的编号关系；已归还时才额外输出归还日期。
void BorrowRecord::display(ostream& output) const {
    output << "记录ID: " << id
           << " | 用户ID: " << userId
           << " | 资源ID: " << resourceId
           << " | 借阅日期: " << borrowDate
           << " | 应还日期: " << dueDate;
    if (returned) {
        output << " | 归还日期: " << returnDate;
    }
    output << " | 状态: " << (returned ? "已归还" : "借阅中") << endl;
}
