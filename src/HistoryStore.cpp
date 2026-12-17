#include "HistoryStore.hpp"

#include <ctime>

namespace browser {

HistoryStore::HistoryStore() : tree_(), urlIndex_(101), lastTime_(0) {}

HistoryStore::~HistoryStore() {}

long long HistoryStore::recordVisit(const std::string& url) {
    long long now = (long long)std::time(nullptr);
    if (now <= lastTime_) now = lastTime_ + 1;
    lastTime_ = now;
    tree_.insert(now, url);
    urlIndex_.insert(url, now);
    return now;
}

bool HistoryStore::importVisit(long long time, const std::string& url) {
    if (time <= 0) return false;
    if (!tree_.insert(time, url)) return false;
    if (time > lastTime_) lastTime_ = time;

    long long latest = -1;
    if (!urlIndex_.find(url, latest) || time >= latest) {
        urlIndex_.insert(url, time);
    }
    return true;
}

bool HistoryStore::searchByUrl(const std::string& url, long long& visitTime) const {
    if (!urlIndex_.find(url, visitTime)) return false;
    return tree_.find(visitTime) != nullptr;
}

int HistoryStore::deleteRange(long long fromTime, long long toTime) {
    if (fromTime > toTime) return 0;

    int removed = 0;
    while (true) {
        long long key = tree_.firstAtOrAfter(fromTime);
        if (key == -1 || key > toTime) break;
        std::string url;
        if (!tree_.remove(key, url)) break;
        ++removed;
    }
    if (removed > 0) rebuildUrlIndex();
    return removed;
}

void HistoryStore::rebuildUrlIndex() {
    urlIndex_.clear();
    int count = tree_.size();
    if (count == 0) return;

    AVLTree::Visit* visits = new AVLTree::Visit[count];
    int filled = tree_.fillSorted(visits, count);
    for (int i = 0; i < filled; ++i) {
        urlIndex_.insert(visits[i].url, visits[i].time);
    }
    delete[] visits;
}

AVLTree::Visit* HistoryStore::snapshot(int& countOut) const {
    countOut = tree_.size();
    if (countOut == 0) return nullptr;

    AVLTree::Visit* visits = new AVLTree::Visit[countOut];
    countOut = tree_.fillSorted(visits, countOut);
    return visits;
}

void HistoryStore::clear() {
    tree_.clear();
    urlIndex_.clear();
    lastTime_ = 0;
}

}  // namespace browser
