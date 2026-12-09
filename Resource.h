/*
 * 资源抽象基类：提取图书、杂志、电子资源共有的数据和操作。
 * 答辩重点：封装、纯虚函数、运行时多态、虚析构函数。
 */
#ifndef RESOURCE_H
#define RESOURCE_H

#include <string>
#include <iosfwd>
class Resource {
// private 将内部状态封装起来，外部通过成员函数操作，避免随意修改库存。
private:
    // 资源编号。系统内定位资源使用它，而不是依赖可能重复的名称。
    int id;
    std::string title;
    // 总量与可借数量分开保存；已借出数量 = totalCopies - availableCopies。
    int totalCopies;
    int availableCopies;

public:
    Resource();
    Resource(int id, const std::string& title, int totalCopies);
    // 虚析构函数：通过基类指针删除派生对象时，完整调用派生类的析构过程。
    // unique_ptr<Resource> 销毁资源时也依赖这一点；default 使用编译器生成的实现。
    virtual ~Resource() = default;
    // 末尾 const 表示成员函数不修改当前对象，可通过 const 对象调用。
    int getId() const;
    std::string getTitle() const;
    int getTotalCopies() const;
    int getAvailableCopies() const;
    void setTitle(const std::string& title);
    // 调整总量时保留已有借出数量；新总量不能小于已借出量，成功返回 true。
    bool setTotalCopies(int totalCopies);
    // 虚函数策略：实体资源限制库存，电子资源重写为不限数量。
    virtual bool hasUnlimitedCopies() const { return false; }
    bool isAvailable() const;
    bool borrow();
    bool returnResource();
    // 纯虚函数：要求派生类给出类型标识，因此 Resource 是抽象类，不能直接实例化。
    virtual std::string getType() const = 0;
    // 虚函数：基类提供公共显示，派生类可以重写。通过基类指针调用时按实际类型选择实现。
    // ostream 引用可接收 cout 或字符串流，方便控制台输出和测试。
    virtual void display(std::ostream& output) const;
};

#endif
