/*
 * 普通图书类：公有继承 Resource，补充 ISBN、作者和出版社。
 * 继承公共库存操作，重写类型标识与显示函数。
 */
#ifndef BOOK_H
#define BOOK_H

#include <string>
#include "Resource.h"
// public 继承表达“普通图书是一种资源”，可将 Book 指针转换成 Resource 指针。
class Book : public Resource {
private:
    std::string isbn;
    std::string author;
    std::string publisher;

public:
    Book();
    Book(int id, const std::string& isbn, const std::string& title,
         const std::string& author, const std::string& publisher, int totalCopies);

    std::string getIsbn() const;
    std::string getAuthor() const;
    std::string getPublisher() const;

    void setAuthor(const std::string& author);

    // override 要求编译器检查该函数确实重写了基类虚函数，避免签名写错。
    std::string getType() const override;
    void display(std::ostream& output) const override;

    // static 表示不依赖具体图书对象，可直接用 Book::isValidIsbn 调用。
    // 当前仅做非空和长度检查，没有实现 ISBN 校验位算法。
    static bool isValidIsbn(const std::string& isbn);
};

#endif
