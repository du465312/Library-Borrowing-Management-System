/*
 * 用户数据类：描述借阅人身份和借阅上限。
 * 学生、教师目前只存在属性差异，因此使用枚举区分，没有额外建立继承体系。
 */
#ifndef USER_H
#define USER_H

#include <iosfwd>
#include <string>

// 强类型枚举限制身份范围，代码用 Student/Teacher，界面用中文名称。
enum class UserRole { Student, Teacher };

class User {
private:
    int id;
    // 这里表示学号/工号，不是登录账号；当前项目没有密码登录功能。
    std::string username;
    std::string name;
    // 允许同时持有的未归还资源数量，历史已归还记录不占用额度。
    int maxBorrow;
    UserRole role;

public:
    User();
    User(int id, const std::string& username, const std::string& name, int maxBorrow,
         UserRole role = UserRole::Student);

    // 身份默认上限：学生 5，教师 10；添加时还可以指定自定义值。
    static int defaultBorrowLimit(UserRole role);
    static const char* roleCode(UserRole role);
    static const char* roleName(UserRole role);
    // 加载文件时把 STUDENT/TEACHER 文本转换回枚举；未知值返回 false。
    static bool parseRole(const std::string& code, UserRole& role);

    // getter 用于读取私有数据；setter 用于修改。跨对象的借阅数量校验在 Library 中。
    int getId() const;
    std::string getUsername() const;
    std::string getName() const;
    int getMaxBorrow() const;
    UserRole getRole() const;

    void setName(const std::string& name);
    void setMaxBorrow(int maxBorrow);
    void setRole(UserRole role);

    void display(std::ostream& output) const;
};

#endif
