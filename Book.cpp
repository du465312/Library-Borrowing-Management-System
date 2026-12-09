/*
 * 普通图书实现：构造时初始化基类公共数据，再初始化图书专有数据。
 */

#include "Book.h"
#include <ostream>
using namespace std;

Book::Book()
    : Resource(), isbn(""), author(""), publisher("") {
}

// 构造派生类之前先用 Resource(...) 初始化基类，再初始化 isbn、author、publisher。
Book::Book(int id, const string& isbn, const string& title,
           const string& author, const string& publisher, int totalCopies)
    : Resource(id, title, totalCopies), isbn(isbn), author(author), publisher(publisher) {
}

string Book::getIsbn() const { return isbn; }
string Book::getAuthor() const { return author; }
string Book::getPublisher() const { return publisher; }

void Book::setAuthor(const string& author) { this->author = author; }
string Book::getType() const { return "BOOK"; }
// 虚函数重写：通过 Resource 指针访问 Book 时，会进入这里。
void Book::display(ostream& output) const {
    output << "[普通图书] ";
    // 显式调用基类版本，复用公共字段输出，避免重复写编号、名称和库存。
    Resource::display(output);
    output << " | ISBN: " << isbn
           << " | 作者: " << author
           << " | 出版社: " << publisher
           << endl;
}

// 当前是课程演示用的基础检查：长度至少为 10；不验证字符组成或 ISBN 校验位。
bool Book::isValidIsbn(const string& isbn) {
    return !isbn.empty() && isbn.length() >= 10;
}
