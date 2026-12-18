#include "FileStore.hpp"

#include <fstream>
#include <iostream>

namespace browser {

namespace {

std::string trimLeft(const std::string& text) {
    int start = 0;
    while (start < (int)text.size() && (text[start] == ' ' || text[start] == '\t')) ++start;
    return text.substr(start);
}

}  // namespace

FileStore::FileStore(const std::string& path) : path_(path) {}

FileStore::~FileStore() {}

bool FileStore::save(const BrowserSession& session) const {
    std::ofstream out(path_.c_str());
    if (!out.is_open()) return false;

    out << "BROWSER_STATE 1\n";

    int tabCount = session.tabs().size();
    out << "TABS " << tabCount << ' ' << session.tabs().cursorIndex() << '\n';
    if (tabCount > 0) {
        std::string* tabs = new std::string[tabCount];
        session.tabs().fillArray(tabs, tabCount);
        for (int i = 0; i < tabCount; ++i) out << "TAB " << tabs[i] << '\n';
        delete[] tabs;
    }

    int backCount = session.backStack().size();
    out << "BACK " << backCount << '\n';
    for (int i = 0; i < backCount; ++i) out << "URL " << session.backStack().at(i) << '\n';

    int forwardCount = session.forwardStack().size();
    out << "FORWARD " << forwardCount << '\n';
    for (int i = 0; i < forwardCount; ++i) out << "URL " << session.forwardStack().at(i) << '\n';

    int visitCount = 0;
    AVLTree::Visit* visits = session.history().snapshot(visitCount);
    out << "HISTORY " << visitCount << '\n';
    for (int i = 0; i < visitCount; ++i) {
        out << "VISIT " << visits[i].time << ' ' << visits[i].url << '\n';
    }
    delete[] visits;

    int cacheCount = 0;
    LfuCache::CacheInfo* entries = session.cache().snapshot(cacheCount);
    out << "CACHE " << session.cache().hits() << ' ' << session.cache().misses() << ' '
        << session.cache().evictions() << ' ' << session.cache().capacity() << ' '
        << cacheCount << '\n';
    for (int i = 0; i < cacheCount; ++i) {
        out << "CACHEENTRY " << entries[i].url << ' ' << entries[i].frequency << ' '
            << entries[i].lastUsed << ' ' << entries[i].content << '\n';
    }
    delete[] entries;

    int pageCount = 0;
    int linkCount = 0;
    std::string* pages = session.graph().listPages(pageCount);
    Graph::EdgeRecord* links = session.graph().listLinks(linkCount);
    out << "GRAPH " << pageCount << ' ' << linkCount << '\n';
    for (int i = 0; i < pageCount; ++i) out << "NODE " << pages[i] << '\n';
    for (int i = 0; i < linkCount; ++i) out << "EDGE " << links[i].from << ' ' << links[i].to << '\n';
    delete[] pages;
    delete[] links;

    out << "END\n";
    return true;
}

bool FileStore::load(BrowserSession& session) const {
    std::ifstream in(path_.c_str());
    if (!in.is_open()) return false;

    std::string token;
    int version = 0;
    if (!(in >> token >> version)) return false;
    if (token != "BROWSER_STATE" || version != 1) return false;

    int tabCount = 0;
    int activeIndex = 0;
    if (!(in >> token >> tabCount >> activeIndex) || token != "TABS") return false;
    session.tabs().clear();
    for (int i = 0; i < tabCount; ++i) {
        std::string url;
        if (!(in >> token >> url) || token != "TAB") return false;
        session.tabs().append(url);
    }
    session.tabs().moveCursor(activeIndex);

    int backCount = 0;
    if (!(in >> token >> backCount) || token != "BACK") return false;
    session.backStack().clear();
    for (int i = 0; i < backCount; ++i) {
        std::string url;
        if (!(in >> token >> url) || token != "URL") return false;
        session.backStack().push(url);
    }

    int forwardCount = 0;
    if (!(in >> token >> forwardCount) || token != "FORWARD") return false;
    session.forwardStack().clear();
    for (int i = 0; i < forwardCount; ++i) {
        std::string url;
        if (!(in >> token >> url) || token != "URL") return false;
        session.forwardStack().push(url);
    }

    int visitCount = 0;
    if (!(in >> token >> visitCount) || token != "HISTORY") return false;
    session.history().clear();
    for (int i = 0; i < visitCount; ++i) {
        long long time = 0;
        std::string url;
        if (!(in >> token >> time >> url) || token != "VISIT") return false;
        session.history().importVisit(time, url);
    }

    int hits = 0;
    int misses = 0;
    int evictions = 0;
    int savedCapacity = 0;
    int cacheCount = 0;
    if (!(in >> token >> hits >> misses >> evictions >> savedCapacity >> cacheCount) ||
        token != "CACHE") {
        return false;
    }
    (void)savedCapacity;
    session.cache().clear();
    for (int i = 0; i < cacheCount && i < session.cache().capacity(); ++i) {
        std::string url;
        int frequency = 0;
        long long lastUsed = 0;
        std::string content;
        if (!(in >> token >> url >> frequency >> lastUsed) || token != "CACHEENTRY") return false;
        std::getline(in, content);
        session.cache().restoreEntry(url, trimLeft(content), frequency, lastUsed);
    }
    session.cache().restoreStats(hits, misses, evictions);

    int pageCount = 0;
    int linkCount = 0;
    if (!(in >> token >> pageCount >> linkCount) || token != "GRAPH") return false;
    session.graph().clear();
    for (int i = 0; i < pageCount; ++i) {
        std::string url;
        if (!(in >> token >> url) || token != "NODE") return false;
        session.graph().addPage(url);
    }
    for (int i = 0; i < linkCount; ++i) {
        std::string from;
        std::string to;
        if (!(in >> token >> from >> to) || token != "EDGE") return false;
        session.graph().addLink(from, to);
    }

    if (!(in >> token) || token != "END") return false;
    return true;
}

}  // namespace browser
