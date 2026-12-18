#pragma once

namespace browser {

// LIFO stack on a dynamic array, used for back/forward navigation.
template <typename T>
class Stack {
public:
    explicit Stack(int initialCapacity = 8)
        : data_(nullptr), capacity_(initialCapacity > 0 ? initialCapacity : 1), size_(0) {
        data_ = new T[capacity_];
    }

    ~Stack() { delete[] data_; }

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& value) {
        if (size_ == capacity_) grow();
        data_[size_] = value;
        ++size_;
    }

    bool pop(T& out) {
        if (size_ == 0) return false;
        out = data_[size_ - 1];
        --size_;
        return true;
    }

    bool empty() const { return size_ == 0; }
    int size() const { return size_; }
    // Index 0 is the bottom of the stack.
    const T& at(int index) const { return data_[index]; }
    void clear() { size_ = 0; }

private:
    void grow() {
        int newCapacity = capacity_ * 2;
        T* fresh = new T[newCapacity];
        for (int i = 0; i < size_; ++i) fresh[i] = data_[i];
        delete[] data_;
        data_ = fresh;
        capacity_ = newCapacity;
    }

    T* data_;
    int capacity_;
    int size_;
};

}  // namespace browser
