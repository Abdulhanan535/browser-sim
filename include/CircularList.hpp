#pragma once

namespace browser {

// Circular doubly linked list with a moving cursor, used for browser tabs.
template <typename T>
class CircularList {
public:
    CircularList() : head_(nullptr), cursor_(nullptr), size_(0) {}

    ~CircularList() { clear(); }

    CircularList(const CircularList&) = delete;
    CircularList& operator=(const CircularList&) = delete;

    bool empty() const { return size_ == 0; }
    int size() const { return size_; }

    // Appends at the tail; cursor moves to the new node.
    void append(const T& value) {
        Node* node = new Node{value, nullptr, nullptr};
        if (head_ == nullptr) {
            head_ = cursor_ = node;
            node->prev = node->next = node;
        } else {
            Node* tail = head_->prev;
            node->prev = tail;
            node->next = head_;
            tail->next = node;
            head_->prev = node;
            cursor_ = node;
        }
        ++size_;
    }

    bool removeCurrent() {
        if (cursor_ == nullptr) return false;
        Node* victim = cursor_;
        if (size_ == 1) {
            delete victim;
            head_ = cursor_ = nullptr;
            size_ = 0;
            return true;
        }
        if (victim == head_) head_ = victim->next;
        cursor_ = victim->next;
        victim->prev->next = victim->next;
        victim->next->prev = victim->prev;
        delete victim;
        --size_;
        return true;
    }

    bool next() {
        if (size_ <= 1) return false;
        cursor_ = cursor_->next;
        return true;
    }

    bool previous() {
        if (size_ <= 1) return false;
        cursor_ = cursor_->prev;
        return true;
    }

    T& current() { return cursor_->value; }
    const T& current() const { return cursor_->value; }

    int fillArray(T* out, int capacity) const {
        int copied = 0;
        Node* node = head_;
        while (node != nullptr && copied < capacity) {
            out[copied] = node->value;
            ++copied;
            node = node->next;
            if (node == head_) break;
        }
        return copied;
    }

    int cursorIndex() const {
        int index = 0;
        Node* node = head_;
        while (node != nullptr) {
            if (node == cursor_) return index;
            node = node->next;
            ++index;
            if (node == head_) break;
        }
        return 0;
    }

    void moveCursor(int index) {
        if (size_ == 0 || index < 0) return;
        index = index % size_;
        Node* node = head_;
        for (int i = 0; i < index; ++i) node = node->next;
        cursor_ = node;
    }

    void clear() {
        if (head_ == nullptr) {
            cursor_ = nullptr;
            size_ = 0;
            return;
        }
        Node* node = head_;
        int remaining = size_;
        while (remaining > 0) {
            Node* next = node->next;
            delete node;
            node = next;
            --remaining;
        }
        head_ = cursor_ = nullptr;
        size_ = 0;
    }

private:
    struct Node {
        T value;
        Node* prev;
        Node* next;
    };

    Node* head_;
    Node* cursor_;
    int size_;
};

}  // namespace browser
