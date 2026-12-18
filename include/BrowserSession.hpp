#pragma once

#include <string>

#include "CircularList.hpp"
#include "Graph.hpp"
#include "HistoryStore.hpp"
#include "LfuCache.hpp"
#include "Stack.hpp"

namespace browser {

// One browsing session: navigation stacks, open tabs, visit history,
// LFU page cache and the page link graph.
class BrowserSession {
public:
    explicit BrowserSession(int cacheCapacity = 5);
    ~BrowserSession();

    BrowserSession(const BrowserSession&) = delete;
    BrowserSession& operator=(const BrowserSession&) = delete;

    bool openUrl(const std::string& url, std::string& page, bool& cacheHit);
    bool back(std::string& page, bool& cacheHit);
    bool forward(std::string& page, bool& cacheHit);

    bool newTab(const std::string& url, std::string& page, bool& cacheHit);
    bool closeTab();
    bool nextTab();
    bool previousTab();

    std::string activeUrl() const;
    int tabCount() const { return tabs_.size(); }

    HistoryStore& history() { return history_; }
    const HistoryStore& history() const { return history_; }
    LfuCache& cache() { return cache_; }
    const LfuCache& cache() const { return cache_; }
    Graph& graph() { return graph_; }
    const Graph& graph() const { return graph_; }
    Stack<std::string>& backStack() { return backStack_; }
    const Stack<std::string>& backStack() const { return backStack_; }
    Stack<std::string>& forwardStack() { return forwardStack_; }
    const Stack<std::string>& forwardStack() const { return forwardStack_; }
    CircularList<std::string>& tabs() { return tabs_; }
    const CircularList<std::string>& tabs() const { return tabs_; }

private:
    std::string renderPage(const std::string& url) const;
    std::string loadPage(const std::string& url, bool& cacheHit);

    Stack<std::string> backStack_;
    Stack<std::string> forwardStack_;
    CircularList<std::string> tabs_;
    HistoryStore history_;
    LfuCache cache_;
    Graph graph_;
};

}  // namespace browser
