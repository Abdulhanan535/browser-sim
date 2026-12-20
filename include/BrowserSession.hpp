#pragma once

#include <string>

#include "CircularList.hpp"
#include "Graph.hpp"
#include "HistoryStore.hpp"
#include "LfuCache.hpp"
#include "Stack.hpp"

using namespace std;

namespace browser {

// One browsing session: navigation stacks, open tabs, visit history,
// LFU page cache and the page link graph.
class BrowserSession {
public:
    explicit BrowserSession(int cacheCapacity = 5);
    ~BrowserSession();

    BrowserSession(const BrowserSession&) = delete;
    BrowserSession& operator=(const BrowserSession&) = delete;

    bool openUrl(const string& url, string& page, bool& cacheHit);
    bool back(string& page, bool& cacheHit);
    bool forward(string& page, bool& cacheHit);

    bool newTab(const string& url, string& page, bool& cacheHit);
    bool closeTab();
    bool nextTab();
    bool previousTab();

    string activeUrl() const;
    int tabCount() const { return tabs_.size(); }

    HistoryStore& history() { return history_; }
    const HistoryStore& history() const { return history_; }
    LfuCache& cache() { return cache_; }
    const LfuCache& cache() const { return cache_; }
    Graph& graph() { return graph_; }
    const Graph& graph() const { return graph_; }
    Stack<string>& backStack() { return backStack_; }
    const Stack<string>& backStack() const { return backStack_; }
    Stack<string>& forwardStack() { return forwardStack_; }
    const Stack<string>& forwardStack() const { return forwardStack_; }
    CircularList<string>& tabs() { return tabs_; }
    const CircularList<string>& tabs() const { return tabs_; }

private:
    string renderPage(const string& url) const;
    string loadPage(const string& url, bool& cacheHit);

    Stack<string> backStack_;
    Stack<string> forwardStack_;
    CircularList<string> tabs_;
    HistoryStore history_;
    LfuCache cache_;
    Graph graph_;
};

}  // namespace browser
