#pragma once

#include <string>

namespace browser {

template <typename Value>
class HashTable {
public:
    explicit HashTable(int bucketCount = 101);
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void insert(const std::string& key, const Value& value);
    bool find(const std::string& key, Value& out) const;
    bool contains(const std::string& key) const;
    bool remove(const std::string& key);
    void clear();
    int size() const { return count_; }

    template <typename Function>
    void forEach(Function function) const {
        for (int b = 0; b < bucketCount_; ++b) {
            Node* node = buckets_[b];
            while (node != nullptr) {
                function(node->key, node->value);
                node = node->next;
            }
        }
    }

private:
    struct Node {
        std::string key;
        Value value;
        Node* next;
    };

    int bucketIndex(const std::string& key) const;
    void insertExisting(const std::string& key, const Value& value);
    void rehash(int newBucketCount);
    void destroy();
    static unsigned long hashOf(const std::string& key);

    int bucketCount_;
    int count_;
    Node** buckets_;
};

template <typename Value>
unsigned long HashTable<Value>::hashOf(const std::string& key) {
    unsigned long hash = 5381;
    for (int i = 0; i < (int)key.size(); ++i) {
        hash = hash * 33 + (unsigned char)key[i];
    }
    return hash;
}

template <typename Value>
HashTable<Value>::HashTable(int bucketCount)
    : bucketCount_(bucketCount > 0 ? bucketCount : 7), count_(0) {
    buckets_ = new Node*[bucketCount_];
    for (int i = 0; i < bucketCount_; ++i) buckets_[i] = nullptr;
}

template <typename Value>
HashTable<Value>::~HashTable() {
    destroy();
}

template <typename Value>
int HashTable<Value>::bucketIndex(const std::string& key) const {
    return (int)(hashOf(key) % (unsigned long)bucketCount_);
}

template <typename Value>
void HashTable<Value>::insertExisting(const std::string& key, const Value& value) {
    int b = bucketIndex(key);
    Node* node = buckets_[b];
    while (node != nullptr) {
        if (node->key == key) {
            node->value = value;
            return;
        }
        node = node->next;
    }
    Node* fresh = new Node{key, value, buckets_[b]};
    buckets_[b] = fresh;
    ++count_;
}

template <typename Value>
void HashTable<Value>::rehash(int newBucketCount) {
    Node** oldBuckets = buckets_;
    int oldBucketCount = bucketCount_;

    buckets_ = new Node*[newBucketCount];
    for (int i = 0; i < newBucketCount; ++i) buckets_[i] = nullptr;
    bucketCount_ = newBucketCount;
    count_ = 0;

    for (int b = 0; b < oldBucketCount; ++b) {
        Node* node = oldBuckets[b];
        while (node != nullptr) {
            Node* next = node->next;
            insertExisting(node->key, node->value);
            delete node;
            node = next;
        }
    }
    delete[] oldBuckets;
}

template <typename Value>
void HashTable<Value>::insert(const std::string& key, const Value& value) {
    if (count_ + 1 > bucketCount_ * 2) rehash(bucketCount_ * 2 + 1);
    insertExisting(key, value);
}

template <typename Value>
bool HashTable<Value>::find(const std::string& key, Value& out) const {
    int b = bucketIndex(key);
    Node* node = buckets_[b];
    while (node != nullptr) {
        if (node->key == key) {
            out = node->value;
            return true;
        }
        node = node->next;
    }
    return false;
}

template <typename Value>
bool HashTable<Value>::contains(const std::string& key) const {
    int b = bucketIndex(key);
    Node* node = buckets_[b];
    while (node != nullptr) {
        if (node->key == key) return true;
        node = node->next;
    }
    return false;
}

template <typename Value>
bool HashTable<Value>::remove(const std::string& key) {
    int b = bucketIndex(key);
    Node* node = buckets_[b];
    Node* previous = nullptr;
    while (node != nullptr) {
        if (node->key == key) {
            if (previous == nullptr) buckets_[b] = node->next;
            else previous->next = node->next;
            delete node;
            --count_;
            return true;
        }
        previous = node;
        node = node->next;
    }
    return false;
}

template <typename Value>
void HashTable<Value>::destroy() {
    clear();
    delete[] buckets_;
    buckets_ = nullptr;
    bucketCount_ = 0;
}

template <typename Value>
void HashTable<Value>::clear() {
    for (int b = 0; b < bucketCount_; ++b) {
        Node* node = buckets_[b];
        while (node != nullptr) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        buckets_[b] = nullptr;
    }
    count_ = 0;
}

}  // namespace browser
