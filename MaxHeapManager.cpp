#include "MaxHeapManager.h"

// 最大堆维护类

void MaxHeapManager::addPrayer(QListWidget* list, QListWidgetItem* newItem) {
    // 添加到列表末尾
    int newIndex = list->count();
    list->insertItem(newIndex, newItem);

    // 执行上浮操作
    swim(list, newIndex);
}

// 维护堆结构（可选）
void MaxHeapManager::heapify(QListWidget* list) {
    int count = list->count();
    if (count <= 1) return;

    // 从最后一个非叶子节点开始下沉
    for (int i = (count / 2) - 1; i >= 0; i--) {
        sink(list, count, i);
    }
}

void MaxHeapManager::swim(QListWidget* list, int index) {
    while (index > 0) {
        int parentIndex = (index - 1) / 2;
        int currentWeight = itemWeight(list->item(index));
        int parentWeight = itemWeight(list->item(parentIndex));

        if (currentWeight > parentWeight) {
            swapItems(list, index, parentIndex);
            index = parentIndex;
        } else {
            break;
        }
    }
}

void MaxHeapManager::sink(QListWidget* list, int n, int index) {
    while (true) {
        int largest = index;
        int left = 2 * index + 1;
        int right = 2 * index + 2;

        int largestWeight = itemWeight(list->item(largest));
        int leftWeight = (left < n) ? itemWeight(list->item(left)) : INT_MIN;
        int rightWeight = (right < n) ? itemWeight(list->item(right)) : INT_MIN;

        if (left < n && leftWeight > largestWeight) {
            largest = left;
            largestWeight = leftWeight;
        }

        if (right < n && rightWeight > largestWeight) {
            largest = right;
        }

        if (largest != index) {
            swapItems(list, index, largest);
            index = largest;
        } else {
            break;
        }
    }
}

int MaxHeapManager::itemWeight(QListWidgetItem* item) {
    return item->data(Qt::UserRole).toInt();
}


void MaxHeapManager::swapItems(QListWidget* list, int index1, int index2) {
    QListWidgetItem* item1 = list->item(index1);
    QListWidgetItem* item2 = list->item(index2);

    // 交换所有数据
    QVariant weight1 = item1->data(Qt::UserRole);
    QString text1 = item1->text();
    QBrush brush1 = item1->background();

    QVariant weight2 = item2->data(Qt::UserRole);
    QString text2 = item2->text();
    QBrush brush2 = item2->background();

    item1->setData(Qt::UserRole, weight2);
    item1->setText(text2);
    item1->setBackground(brush2);

    item2->setData(Qt::UserRole, weight1);
    item2->setText(text1);
    item2->setBackground(brush1);
}
