#include "LfuCache.hpp"

namespace browser {

bool LfuCache::HeapItem::operator<(const HeapItem& other) const {
    if (frequency != other.frequency) return frequency < other.frequency;
    if (lastUsed != other.lastUsed) return lastUsed < other.lastUsed;
    return url < other.url;
}

LfuCache::LfuCache(int capacity)
    : capacity_(capacity > 0 ? capacity : 1),
      size_(0), hits_(0), misses_(0), evictions_(0), tick_(0),
      table_(capacity_ * 2 + 11), heap_(capacity_ > 0 ? capacity_ : 1) {}

LfuCache::~LfuCache() {}

LfuCache::HeapItem LfuCache::makeItem(const std::string& url, const Entry& entry) const {
    HeapItem item;
    item.frequency = entry.frequency;
    item.lastUsed = entry.lastUsed;
    item.url = url;
    return item;
}

bool LfuCache::get(const std::string& url, std::string& content) {
    Entry entry;
    if (!table_.find(url, entry)) {
        ++misses_;
        return false;
    }

    ++hits_;
    ++entry.frequency;
    entry.lastUsed = ++tick_;
    content = entry.content;
    table_.insert(url, entry);
    heap_.push(makeItem(url, entry));
    rebuildHeapIfNeeded();
    return true;
}

void LfuCache::put(const std::string& url, const std::string& content) {
    Entry entry;
    if (table_.find(url, entry)) {
        entry.content = content;
        ++entry.frequency;
        entry.lastUsed = ++tick_;
        table_.insert(url, entry);
        heap_.push(makeItem(url, entry));
        rebuildHeapIfNeeded();
        return;
    }

    if (size_ >= capacity_) evictOne();

    entry.content = content;
    entry.frequency = 1;
    entry.lastUsed = ++tick_;
    table_.insert(url, entry);
    ++size_;
    heap_.push(makeItem(url, entry));
    rebuildHeapIfNeeded();
}

void LfuCache::evictOne() {
    HeapItem item;
    while (heap_.pop(item)) {
        Entry current;
        if (!table_.find(item.url, current)) continue;
        if (current.frequency != item.frequency || current.lastUsed != item.lastUsed) continue;

        table_.remove(item.url);
        --size_;
        ++evictions_;
        return;
    }
}

void LfuCache::rebuildHeap() {
    heap_.clear();
    table_.forEach([this](const std::string& url, const Entry& entry) {
        heap_.push(makeItem(url, entry));
    });
}

void LfuCache::rebuildHeapIfNeeded() {
    if (heap_.size() > 4 * capacity_ + 32) rebuildHeap();
}

bool LfuCache::contains(const std::string& url) const {
    return table_.contains(url);
}

void LfuCache::clear() {
    table_.clear();
    heap_.clear();
    size_ = 0;
    tick_ = 0;
}

void LfuCache::resetStats() {
    hits_ = 0;
    misses_ = 0;
    evictions_ = 0;
}

void LfuCache::restoreStats(int hits, int misses, int evictions) {
    hits_ = hits;
    misses_ = misses;
    evictions_ = evictions;
}

LfuCache::CacheInfo* LfuCache::snapshot(int& countOut) const {
    countOut = table_.size();
    if (countOut == 0) return nullptr;

    CacheInfo* out = new CacheInfo[countOut];
    int index = 0;
    table_.forEach([&out, &index](const std::string& url, const Entry& entry) {
        out[index].url = url;
        out[index].content = entry.content;
        out[index].frequency = entry.frequency;
        out[index].lastUsed = entry.lastUsed;
        ++index;
    });
    return out;
}

void LfuCache::restoreEntry(const std::string& url, const std::string& content,
                            int frequency, long long lastUsed) {
    Entry entry;
    entry.content = content;
    entry.frequency = frequency > 0 ? frequency : 1;
    entry.lastUsed = lastUsed;

    bool exists = table_.contains(url);
    table_.insert(url, entry);
    if (!exists) ++size_;
    if (lastUsed > tick_) tick_ = lastUsed;
    heap_.push(makeItem(url, entry));
    rebuildHeapIfNeeded();
}

}  // namespace browser
