#pragma once
#include "Incident.h"

template <typename T>
class MaxHeap {
private:
    T* items;
    int itemCount;
    int heapCapacity;

    // All heap repairs use the same tie breakers as dispatch, even when removing a specific
    // incident.
    static bool higher(T first, T second) {
        return higherPriority(first, second);
    }

    void exchange(int a, int b) {
        T temp = items[a];
        items[a] = items[b];
        items[b] = temp;
    }

    void grow() {
        int newCapacity = heapCapacity * 2;
        T* replacement = new T[newCapacity];

        // Keeping the same array indices also keeps each parent-child relation, so resizing
        // needs no heap rebuild.
        for (int i = 0; i < itemCount; ++i)
            replacement[i] = items[i];

        delete[] items;
        items = replacement;
        heapCapacity = newCapacity;
    }

    void siftUp(int index) {
        while (index > 0) {
            // The two children 2p + 1 and 2p + 2 both map back to p under integer division.
            int parent = (index - 1) / 2;

            // Once the candidate stops outranking its parent, the rest of the ancestor chain
            // already satisfies heap order.
            if (!higher(items[index], items[parent]))
                break;

            exchange(index, parent);
            index = parent;
        }
    }

    void siftDown(int index) {
        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int best = index;

            // A complete tree can have a final parent with only a left child, so each child
            // needs its own bounds check.
            if (left < itemCount &&
                higher(items[left], items[best]))
                best = left;

            // Compare the right child with the best candidate so far. Comparing
            // only with the parent could bury a higher-priority left child.
            if (right < itemCount &&
                higher(items[right], items[best]))
                best = right;

            if (best == index)
                break;

            exchange(index, best);
            index = best;
        }
    }

public:
    MaxHeap()
        : items(new T[16]),
          itemCount(0),
          heapCapacity(16) {}

    ~MaxHeap() {
        // Incident objects belong to the BST.
        delete[] items;
    }

    MaxHeap(const MaxHeap&) = delete;
    MaxHeap& operator=(const MaxHeap&) = delete;

    void insert(T value) {
        if (itemCount == heapCapacity)
            grow();

        items[itemCount] = value;
        ++itemCount;

        // Appending at the end preserves the complete tree shape. The new
        // leaf has no children, so only its path toward the root can be out of order.
        siftUp(itemCount - 1);
    }

    T peek() const {
        // The empty result relies on T accepting nullptr. This heap is used with incident
        // pointers.
        if (itemCount == 0)
            return nullptr;

        return items[0];
    }

    T extractMax() {
        if (itemCount == 0)
            return nullptr;

        // Save the root pointer before moving the final entry into its slot so callers receive
        // the incident that won priority.
        T result = items[0];
        --itemCount;

        if (itemCount > 0) {
            // Move the last active pointer to the root, then sift it down to restore priority order.
            items[0] = items[itemCount];
            siftDown(0);
        }

        // Clearing the vacated slot drops the heap reference. The caller can still use the
        // returned record.
        items[itemCount] = nullptr;
        return result;
    }

    bool removeById(int id) {
        int index = -1;

        // Assignment requires linear search.
        for (int i = 0; i < itemCount; ++i) {
            if (items[i]->id == id) {
                index = i;
                break;
            }
        }

        if (index == -1)
            return false;

        --itemCount;

        // After decrementing the count, itemCount is the old last index. Removing that element
        // needs no replacement.
        if (index != itemCount) {
            items[index] = items[itemCount];
            items[itemCount] = nullptr;

            // The moved item rises if it outranks its parent. Otherwise repair toward its children.
            if (index > 0 &&
                higher(items[index],
                       items[(index - 1) / 2])) {
                siftUp(index);
            } else {
                siftDown(index);
            }
        } else {
            items[itemCount] = nullptr;
        }

        return true;
    }

    int size() const {
        return itemCount;
    }

    int capacity() const {
        return heapCapacity;
    }
};
