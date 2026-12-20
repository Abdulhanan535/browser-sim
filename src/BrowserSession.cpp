#include "BrowserSession.hpp"

using namespace std;

namespace browser {

BrowserSession::BrowserSession(int cacheCapacity)
    : backStack_(), forwardStack_(), tabs_(), history_(), cache_(cacheCapacity), graph_() {
    tabs_.append("about:blank");
}

BrowserSession::~BrowserSession() {}

string BrowserSession::renderPage(const string& url) const {
    return "page body of " + url;
}

string BrowserSession::loadPage(const string& url, bool& cacheHit) {
    string content;
    cacheHit = cache_.get(url, content);
    if (!cacheHit) {
        content = renderPage(url);
        cache_.put(url, content);
    }
    history_.recordVisit(url);
    graph_.addPage(url);
    return content;
}

bool BrowserSession::openUrl(const string& url, string& page, bool& cacheHit) {
    if (url.empty()) return false;

    string current = tabs_.current();
    if (current != "about:blank") backStack_.push(current);
    forwardStack_.clear();

    tabs_.current() = url;
    page = loadPage(url, cacheHit);
    return true;
}

bool BrowserSession::back(string& page, bool& cacheHit) {
    if (backStack_.empty()) return false;

    forwardStack_.push(tabs_.current());
    string url;
    backStack_.pop(url);
    tabs_.current() = url;
    page = loadPage(url, cacheHit);
    return true;
}

bool BrowserSession::forward(string& page, bool& cacheHit) {
    if (forwardStack_.empty()) return false;

    backStack_.push(tabs_.current());
    string url;
    forwardStack_.pop(url);
    tabs_.current() = url;
    page = loadPage(url, cacheHit);
    return true;
}

bool BrowserSession::newTab(const string& url, string& page, bool& cacheHit) {
    string target = url.empty() ? "about:blank" : url;
    tabs_.append(target);
    cacheHit = false;
    page.clear();
    if (target != "about:blank") page = loadPage(target, cacheHit);
    return true;
}

bool BrowserSession::closeTab() {
    if (tabs_.size() <= 1) return false;
    return tabs_.removeCurrent();
}

bool BrowserSession::nextTab() {
    return tabs_.next();
}

bool BrowserSession::previousTab() {
    return tabs_.previous();
}

string BrowserSession::activeUrl() const {
    if (tabs_.empty()) return "";
    return tabs_.current();
}

}  // namespace browser
