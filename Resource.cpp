/*
 * 资源公共行为的实现：维护总量与可借数量，供三个派生类复用。
 */
#include "Resource.h"
#include <iostream>
using namespace std;

Resource::Resource() : id(0), totalCopies(0), availableCopies(0) {}

// 初始化列表先构造成员；初始没有借出记录，因此可借数量等于总量。
// this->totalCopies 指成员，参数 totalCopies 与成员同名时用 this 区分。
Resource::Resource(int id, const string& title, int totalCopies)
    : id(id), title(title), totalCopies(totalCopies >= 0 ? totalCopies : 0),
      availableCopies(this->totalCopies) {}

int Resource::getId() const { return id; }
string Resource::getTitle() const { return title; }
int Resource::getTotalCopies() const { return totalCopies; }
int Resource::getAvailableCopies() const { return availableCopies; }
void Resource::setTitle(const string& title) { this->title = title; }

// 保持已借出数量不变。例如原来总量 5、可借 3，则已借 2；总量改为 4 后可借应为 2。
bool Resource::setTotalCopies(int totalCopies) {
    if (hasUnlimitedCopies()) return false; // 无限资源不提供总量调整。
    const int borrowed = this->totalCopies - availableCopies;
    // 拒绝负库存，也不能把已经借出的资源从库存中减掉。
    if (totalCopies < 0 || totalCopies < borrowed) return false;
    this->totalCopies = totalCopies;
    availableCopies = totalCopies - borrowed;
    return true;
}

bool Resource::isAvailable() const { return hasUnlimitedCopies() || availableCopies > 0; }
// 每次借阅消耗一个可借单位；库存为 0 时返回 false。
bool Resource::borrow() {
    if (hasUnlimitedCopies()) return true; // 不消耗实体库存，但业务层仍新增记录。
    if (!isAvailable()) return false;
    --availableCopies;
    return true;
}
// 每次归还恢复一个单位，同时防止可借数量超过总量。
bool Resource::returnResource() {
    if (hasUnlimitedCopies()) return true; // 电子资源归还只需由业务层更新记录。
    if (availableCopies >= totalCopies) return false;
    ++availableCopies;
    return true;
}
// 只输出三种资源共有的信息；派生类显示时先调用它，再补充自己的字段。
void Resource::display(ostream& output) const {
    output << "资源ID: " << id << " | 名称: " << title;
    if (hasUnlimitedCopies()) output << " | 可借数量: 不限";
    else output << " | 可借/总量: " << availableCopies << "/" << totalCopies;
}
