#pragma once

#include <string>

#include "HashTable.hpp"
#include "MinHeap.hpp"

using namespace std;

namespace browser {

// Fixed size Least Frequently Used page cache. Lookup is O(1) through the
// hash table, the min-heap decides which page to evict.
class LfuCache {
public:
    explicit LfuCache(int capacity);
    ~LfuCache();

    LfuCache(const LfuCache&) = delete;
    LfuCache& operator=(const LfuCache&) = delete;

    bool get(const string& url, string& content);
    void put(const string& url, const string& content);
    bool contains(const string& url) const;
    void clear();
    void resetStats();

    int size() const { return size_; }
    int capacity() const { return capacity_; }
    int hits() const { return hits_; }
    int misses() const { return misses_; }
    int evictions() const { return evictions_; }

    struct CacheInfo {
        string url;
        string content;
        int frequency;
        long long lastUsed;
    };

    CacheInfo* snapshot(int& countOut) const;
    void restoreEntry(const string& url, const string& content,
                      int frequency, long long lastUsed);
    void restoreStats(int hits, int misses, int evictions);

private:
    struct Entry {
        string content;
        int frequency;
        long long lastUsed;
    };

    struct HeapItem {
        int frequency;
        long long lastUsed;
        string url;
        bool operator<(const HeapItem& other) const;
    };

    void evictOne();
    void rebuildHeap();
    void rebuildHeapIfNeeded();
    HeapItem makeItem(const string& url, const Entry& entry) const;

    int capacity_;
    int size_;
    int hits_;
    int misses_;
    int evictions_;
    long long tick_;
    HashTable<Entry> table_;
    MinHeap<HeapItem> heap_;
};

}  // namespace browser
