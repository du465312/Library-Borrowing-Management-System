/*
 * 电子资源类：公有继承 Resource，增加网址和文件格式。
 * 不限资源库存；仍生成借阅记录，并受用户总借阅上限约束。
 */
#ifndef ELECTRONICRESOURCE_H
#define ELECTRONICRESOURCE_H

#include "Resource.h"

class ElectronicResource : public Resource {
private:
    // url 保存访问地址，format 保存文件格式，例如 PDF；当前不负责下载文件。
    std::string url;
    std::string format;
public:
    ElectronicResource();
    ElectronicResource(int id, const std::string& title, const std::string& url,
                       const std::string& format, int licenses);
    std::string getUrl() const;
    std::string getFormat() const;
    void setUrl(const std::string& url);
    // 提供电子资源的类型标识和专有显示，实现与图书、杂志相同的接口。
    bool hasUnlimitedCopies() const override { return true; }
    std::string getType() const override;
    void display(std::ostream& output) const override;
};

#endif
