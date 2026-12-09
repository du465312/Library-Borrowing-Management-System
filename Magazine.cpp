/*
 * 杂志实现：复用基类信息，显示时补充杂志专有字段。
 */
#include "Magazine.h"
#include <iostream>
using namespace std;

Magazine::Magazine() : Resource() {}
// 通过构造初始化列表复用基类初始化，并填入杂志特有属性。
Magazine::Magazine(int id, const string& title, const string& issn,
                   const string& issue, const string& publisher, int totalCopies)
    : Resource(id, title, totalCopies), issn(issn), issue(issue), publisher(publisher) {}
string Magazine::getIssn() const { return issn; }
string Magazine::getIssue() const { return issue; }
string Magazine::getPublisher() const { return publisher; }
void Magazine::setIssue(const string& issue) { this->issue = issue; }
string Magazine::getType() const { return "MAGAZINE"; }
// 与 Book 使用相同的虚函数接口，但输出杂志的 ISSN 和期号，体现运行时多态。
void Magazine::display(ostream& output) const {
    output << "[杂志] ";
    Resource::display(output);
    output << " | ISSN: " << issn << " | 期号: " << issue
           << " | 出版社: " << publisher << endl;
}
