#pragma once

namespace browser {

// Binary min-heap on a dynamic array. T must provide operator<.
template <typename T>
class MinHeap {
public:
    explicit MinHeap(int initialCapacity = 8)
        : data_(nullptr), capacity_(initialCapacity > 0 ? initialCapacity : 1), size_(0) {
        data_ = new T[capacity_];
    }

    ~MinHeap() { delete[] data_; }

    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    bool empty() const { return size_ == 0; }
    int size() const { return size_; }
    const T& top() const { return data_[0]; }

    void push(const T& value) {
        if (size_ == capacity_) grow();
        data_[size_] = value;
        ++size_;
        siftUp(size_ - 1);
    }

    bool pop(T& out) {
        if (size_ == 0) return false;
        out = data_[0];
        --size_;
        if (size_ > 0) {
            data_[0] = data_[size_];
            siftDown(0);
        }
        return true;
    }

    void clear() { size_ = 0; }

    void setCapacityReset(int newCapacity) {
        if (newCapacity < 1) newCapacity = 1;
        delete[] data_;
        data_ = new T[newCapacity];
        capacity_ = newCapacity;
        size_ = 0;
    }

private:
    void grow() {
        int newCapacity = capacity_ * 2;
        T* fresh = new T[newCapacity];
        for (int i = 0; i < size_; ++i) fresh[i] = data_[i];
        delete[] data_;
        data_ = fresh;
        capacity_ = newCapacity;
    }

    void swapAt(int a, int b) {
        T temp = data_[a];
        data_[a] = data_[b];
        data_[b] = temp;
    }

    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!(data_[index] < data_[parent])) break;
            swapAt(index, parent);
            index = parent;
        }
    }

    void siftDown(int index) {
        while (true) {
            int left = 2 * index + 1;
            int right = left + 1;
            int smallest = index;
            if (left < size_ && data_[left] < data_[smallest]) smallest = left;
            if (right < size_ && data_[right] < data_[smallest]) smallest = right;
            if (smallest == index) break;
            swapAt(index, smallest);
            index = smallest;
        }
    }

    T* data_;
    int capacity_;
    int size_;
};

}  // namespace browser
