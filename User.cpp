/*
 * 用户实现：身份的默认上限、文件标识、中文名称，以及用户信息访问。
 */
#include "User.h"
#include <ostream>
using namespace std;

User::User() : id(0), username(""), name(""), maxBorrow(5), role(UserRole::Student) {
}

// 通过初始化列表设置成员；非正数上限会回退到对应身份默认值。
User::User(int id, const string& username, const string& name, int maxBorrow, UserRole role)
    : id(id), username(username), name(name),
      maxBorrow(maxBorrow > 0 ? maxBorrow : defaultBorrowLimit(role)), role(role) {
}

// 静态函数只根据参数计算，无需先创建一个 User 对象。
int User::defaultBorrowLimit(UserRole role) { return role == UserRole::Teacher ? 10 : 5; }
const char* User::roleCode(UserRole role) { return role == UserRole::Teacher ? "TEACHER" : "STUDENT"; }
const char* User::roleName(UserRole role) { return role == UserRole::Teacher ? "教师" : "学生"; }
// 用稳定的英文标记保存身份，避免文件格式依赖界面上的中文名称。
bool User::parseRole(const string& code, UserRole& role) {
    if (code == "STUDENT") { role = UserRole::Student; return true; }
    if (code == "TEACHER") { role = UserRole::Teacher; return true; }
    return false;
}

int User::getId() const { return id; }
string User::getUsername() const { return username; }
string User::getName() const { return name; }
int User::getMaxBorrow() const { return maxBorrow; }
UserRole User::getRole() const { return role; }

void User::setName(const string& name) { this->name = name; }
// 这里只限制为正数；与借阅记录相关的上限校验在 Library::updateUser 中完成。
void User::setMaxBorrow(int maxBorrow) {
    if (maxBorrow > 0) this->maxBorrow = maxBorrow;
}
void User::setRole(UserRole role) { this->role = role; }

// 将用户信息写入调用方提供的输出流，便于控制台显示或测试。
void User::display(ostream& output) const {
    output << "用户ID: " << id
           << " | 用户名: " << username
           << " | 姓名: " << name
           << " | 身份: " << roleName(role)
           << " | 最大借阅: " << maxBorrow << " 本" << endl;
}
