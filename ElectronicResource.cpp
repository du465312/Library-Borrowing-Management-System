/*
 * 电子资源实现：通过虚函数返回不限库存，借还操作不扣增数量。
 */
#include "ElectronicResource.h"
#include <iostream>
using namespace std;

ElectronicResource::ElectronicResource() : Resource() {}
// licenses 仅保留旧文件和调用接口兼容，不再限制并发借阅数量。
ElectronicResource::ElectronicResource(int id, const string& title, const string& url,
                                       const string& format, int licenses)
    : Resource(id, title, licenses), url(url), format(format) {}
string ElectronicResource::getUrl() const { return url; }
string ElectronicResource::getFormat() const { return format; }
void ElectronicResource::setUrl(const string& url) { this->url = url; }
string ElectronicResource::getType() const { return "ELECTRONIC"; }
// 先展示公共信息，再显示地址和格式；不在这里实现网络访问。
void ElectronicResource::display(ostream& output) const {
    output << "[电子资源] ";
    Resource::display(output);
    output << " | 格式: " << format << " | 地址: " << url
           << " | 资源数量不限，仍受用户借阅上限约束" << endl;
}
