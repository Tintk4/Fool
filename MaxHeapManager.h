#ifndef MAXHEAPMANAGER_H
#define MAXHEAPMANAGER_H

#include<QListWidget>

// 最大堆维护类
class MaxHeapManager {
public:
    // 添加新项
    void addPrayer(QListWidget* list, QListWidgetItem* newItem);

    // 维护堆结构（可选）
    void heapify(QListWidget* list);

private:
    // 上浮操作
    void swim(QListWidget* list, int index);

    // 下沉操作
    void sink(QListWidget* list, int n, int index);

    // 获取项权重
    int itemWeight(QListWidgetItem* item);

    // 交换列表项
    void swapItems(QListWidget* list, int index1, int index2);
};

#endif // MAXHEAPMANAGER_H
