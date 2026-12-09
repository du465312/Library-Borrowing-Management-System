/*
 * 存储类：负责把 Library 的数据保存到文件、从文件恢复。
 * 不保存一个长期打开的文件，也不需要维护自身状态，因此接口是 static。
 */
#ifndef LIBRARYSTORAGE_H
#define LIBRARYSTORAGE_H

#include <string>

// 前置声明减少头文件依赖，函数参数只需要引用，不必在此处展开 Library。
class Library;

class LibraryStorage {
public:
    // save 只读取 Library，因此参数是 const 引用；当前以覆盖方式写入文件。
    static bool save(const Library& library, const std::string& filename);
    // load 需要替换 Library 内容，因此接收可修改引用；返回 false 表示未完成加载。
    static bool load(Library& library, const std::string& filename);
};

#endif
