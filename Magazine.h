/*
 * 杂志类：公有继承 Resource，增加 ISSN、期号和出版社。
 */
#ifndef MAGAZINE_H
#define MAGAZINE_H

#include "Resource.h"

class Magazine : public Resource {
private:
    // ISSN 是连续出版物编号；issue 保存具体期号。
    std::string issn;
    std::string issue;
    std::string publisher;
public:
    Magazine();
    Magazine(int id, const std::string& title, const std::string& issn,
             const std::string& issue, const std::string& publisher, int totalCopies);
    std::string getIssn() const;
    std::string getIssue() const;
    std::string getPublisher() const;
    void setIssue(const std::string& issue);
    // 重写基类虚函数：通过 Resource 指针也能得到杂志类型及其显示内容。
    std::string getType() const override;
    void display(std::ostream& output) const override;
};

#endif
