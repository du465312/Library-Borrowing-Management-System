/*
 * 通用容器工具：函数模板复用按 ID 查找与删除逻辑。
 * 模板定义放在头文件中，调用方才能根据实际类型实例化。
 */
#ifndef COLLECTIONUTILS_H
#define COLLECTIONUTILS_H

#include <algorithm>
#include <memory>
#include <vector>

namespace CollectionUtils {

// T 是待实例化的元素类型，例如 User 或 BorrowRecord；元素需提供 getId()。
// 按顺序比较每个元素，找到返回地址，找不到返回 nullptr，复杂度为 O(n)。
template <typename T>
T* findById(std::vector<T>& items, int id) {
    for (auto& item : items) {
        if (item.getId() == id) return &item;
    }
    return nullptr;
}

template <typename T>
// 只读重载：输入 const 容器，输出 const 指针，调用方不能借此修改对象。
const T* findById(const std::vector<T>& items, int id) {
    for (const auto& item : items) {
        if (item.getId() == id) return &item;
    }
    return nullptr;
}

template <typename T>
// 智能指针容器的重载：item 是 unique_ptr，item.get() 取得其管理的原始指针。
// get() 不释放所有权，资源仍由容器中的 unique_ptr 管理。
T* findById(std::vector<std::unique_ptr<T>>& items, int id) {
    for (auto& item : items) {
        if (item && item->getId() == id) return item.get();
    }
    return nullptr;
}

template <typename T>
// 对应的只读版本，保证 const Library 查询资源时只返回 const Resource*。
const T* findById(const std::vector<std::unique_ptr<T>>& items, int id) {
    for (const auto& item : items) {
        if (item && item->getId() == id) return item.get();
    }
    return nullptr;
}

template <typename T>
// 删除使用 erase-remove 惯用法：remove_if 移动保留项，erase 缩小容器。
// [id] 是 lambda 值捕获，让判断函数记住要删除的编号。
// 被删除资源由 unique_ptr 自动析构，返回值说明容器大小是否发生变化。
bool eraseById(std::vector<std::unique_ptr<T>>& items, int id) {
    const auto oldSize = items.size();
    items.erase(std::remove_if(items.begin(), items.end(), [id](const std::unique_ptr<T>& item) {
        return item && item->getId() == id;
    }), items.end());
    return items.size() != oldSize;
}

} // namespace CollectionUtils

#endif
