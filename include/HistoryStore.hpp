#pragma once

#include <string>

#include "AVLTree.hpp"
#include "HashTable.hpp"

namespace browser {

// Visits in an AVL tree ordered by time, plus a hash table from url to the
// latest visit time.
class HistoryStore {
public:
    HistoryStore();
    ~HistoryStore();

    HistoryStore(const HistoryStore&) = delete;
    HistoryStore& operator=(const HistoryStore&) = delete;

    long long recordVisit(const std::string& url);
    bool importVisit(long long time, const std::string& url);
    bool searchByUrl(const std::string& url, long long& visitTime) const;
    int deleteRange(long long fromTime, long long toTime);
    AVLTree::Visit* snapshot(int& countOut) const;
    void clear();

    int size() const { return tree_.size(); }
    int height() const { return tree_.height(); }

private:
    void rebuildUrlIndex();

    AVLTree tree_;
    HashTable<long long> urlIndex_;
    long long lastTime_;
};

}  // namespace browser
