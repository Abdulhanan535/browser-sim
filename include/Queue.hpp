#pragma once

namespace browser {

// FIFO queue on a singly linked list.
template <typename T>
class Queue {
public:
    Queue() : head_(nullptr), tail_(nullptr), size_(0) {}

    ~Queue() { clear(); }

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void push(const T& value) {
        Node* node = new Node{value, nullptr};
        if (tail_ == nullptr) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
    }

    bool pop(T& out) {
        if (head_ == nullptr) return false;
        Node* victim = head_;
        out = victim->value;
        head_ = victim->next;
        if (head_ == nullptr) tail_ = nullptr;
        delete victim;
        --size_;
        return true;
    }

    bool empty() const { return head_ == nullptr; }
    int size() const { return size_; }

    void clear() {
        Node* node = head_;
        while (node != nullptr) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        head_ = tail_ = nullptr;
        size_ = 0;
    }

private:
    struct Node {
        T value;
        Node* next;
    };

    Node* head_;
    Node* tail_;
    int size_;
};

}  // namespace browser
