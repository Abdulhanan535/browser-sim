#include "Cli.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>

namespace browser {

namespace {

bool isSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

std::string trim(const std::string& text) {
    int begin = 0;
    int end = (int)text.size();
    while (begin < end && isSpace(text[begin])) ++begin;
    while (end > begin && isSpace(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

bool parseLongLong(const std::string& text, long long& value) {
    std::string clean = trim(text);
    if (clean.empty()) return false;

    int index = 0;
    bool negative = false;
    if (clean[index] == '-' || clean[index] == '+') {
        negative = clean[index] == '-';
        ++index;
    }
    if (index >= (int)clean.size()) return false;

    long long result = 0;
    for (; index < (int)clean.size(); ++index) {
        char ch = clean[index];
        if (ch < '0' || ch > '9') return false;
        int digit = ch - '0';
        if (result > (9223372036854775807LL - digit) / 10) return false;
        result = result * 10 + digit;
    }
    value = negative ? -result : result;
    return true;
}

bool validUrlToken(const std::string& url) {
    if (url.empty()) return false;
    for (int i = 0; i < (int)url.size(); ++i) {
        if (isSpace(url[i])) return false;
    }
    return true;
}

std::string promptLine(const std::string& label) {
    std::cout << label;
    std::string line;
    if (!std::getline(std::cin, line)) return "";
    return trim(line);
}

void printPageResult(const std::string& page, bool cacheHit) {
    std::cout << (cacheHit ? "[cache hit] " : "[cache miss] ") << page << '\n';
}

}  // namespace

Cli::Cli(int cacheCapacity, const std::string& statePath)
    : session_(cacheCapacity), store_(statePath) {}

Cli::~Cli() {}

void Cli::printMenu() const {
    std::cout << "\n===== Browser History and Cache Simulator (P18) =====\n"
              << " 1  Open URL in current tab\n"
              << " 2  Back\n"
              << " 3  Forward\n"
              << " 4  New tab\n"
              << " 5  Next tab\n"
              << " 6  Previous tab\n"
              << " 7  Close current tab\n"
              << " 8  List tabs\n"
              << " 9  Search history by URL\n"
              << "10  Show full history\n"
              << "11  Delete history in time range\n"
              << "12  Add link between pages\n"
              << "13  Crawl from page (BFS depth K)\n"
              << "14  Rank pages by incoming links\n"
              << "15  Show cache and stats\n"
              << "16  Clear cache\n"
              << "17  Load dataset file\n"
              << "18  Save state\n"
              << "19  Load state\n"
              << " 0  Exit\n";
}

void Cli::listTabs(std::ostream& out) const {
    int count = session_.tabs().size();
    int active = session_.tabs().cursorIndex();
    out << "Tabs (" << count << "):\n";
    if (count == 0) return;

    std::string* tabs = new std::string[count];
    int filled = session_.tabs().fillArray(tabs, count);
    for (int i = 0; i < filled; ++i) {
        out << (i == active ? "  * [" : "    [") << i << "] " << tabs[i] << '\n';
    }
    delete[] tabs;
}

void Cli::showHistory(std::ostream& out) const {
    int count = 0;
    AVLTree::Visit* visits = session_.history().snapshot(count);
    if (count == 0) {
        out << "History is empty.\n";
        delete[] visits;
        return;
    }
    out << "History (" << count << " visits, tree height " << session_.history().height() << "):\n";
    for (int i = 0; i < count; ++i) {
        out << "  " << visits[i].time << "  " << visits[i].url << '\n';
    }
    delete[] visits;
}

void Cli::showCache(std::ostream& out) const {
    int count = 0;
    LfuCache::CacheInfo* entries = session_.cache().snapshot(count);
    out << "Cache " << session_.cache().size() << '/' << session_.cache().capacity()
        << "  hits " << session_.cache().hits()
        << "  misses " << session_.cache().misses()
        << "  evictions " << session_.cache().evictions() << '\n';
    for (int i = 0; i < count; ++i) {
        out << "  " << entries[i].url << "  freq " << entries[i].frequency
            << "  lastUsed " << entries[i].lastUsed << "  [" << entries[i].content << "]\n";
    }
    delete[] entries;
    if (count == 0) out << "  (cache empty)\n";
}

void Cli::handleOpen(std::ostream& out) {
    std::string url = promptLine("URL: ");
    if (!validUrlToken(url)) {
        out << "Invalid URL, expected a non empty value without spaces.\n";
        return;
    }

    std::string page;
    bool hit = false;
    if (session_.openUrl(url, page, hit)) printPageResult(page, hit);
    else out << "Could not open URL.\n";
}

void Cli::handleRangeDelete(std::ostream& out) {
    std::string fromText = promptLine("From visit time: ");
    std::string toText = promptLine("To visit time: ");
    long long from = 0;
    long long to = 0;
    if (!parseLongLong(fromText, from) || !parseLongLong(toText, to)) {
        out << "Invalid time range, numbers expected.\n";
        return;
    }
    int removed = session_.history().deleteRange(from, to);
    out << "Removed " << removed << " history visits.\n";
}

void Cli::handleAddLink(std::ostream& out) {
    std::string from = promptLine("From page: ");
    std::string to = promptLine("To page: ");
    if (!validUrlToken(from) || !validUrlToken(to)) {
        out << "Invalid page URL.\n";
        return;
    }
    session_.graph().addPage(from);
    session_.graph().addPage(to);
    if (session_.graph().addLink(from, to)) out << "Link added.\n";
    else out << "Link already exists.\n";
}

void Cli::handleCrawl(std::ostream& out) {
    std::string start = promptLine("Start page: ");
    std::string depthText = promptLine("Max depth K: ");
    long long depth = 0;
    if (!validUrlToken(start) || !parseLongLong(depthText, depth) || depth < 0 || depth > 50) {
        out << "Invalid crawl input.\n";
        return;
    }
    if (!session_.graph().hasPage(start)) {
        out << "Page not in graph.\n";
        return;
    }
    out << "BFS crawl up to depth " << depth << ":\n";
    int visited = session_.graph().crawlBfs(start, (int)depth, out);
    out << "Visited " << visited << " pages.\n";
}

int Cli::loadDataset(const std::string& path, std::ostream& out) {
    std::ifstream in(path.c_str());
    if (!in.is_open()) {
        out << "Could not open dataset file: " << path << '\n';
        return -1;
    }

    int records = 0;
    std::string type;
    while (in >> type) {
        if (type == "VISIT") {
            long long time = 0;
            std::string url;
            if (!(in >> time >> url)) break;
            session_.history().importVisit(time, url);
            session_.graph().addPage(url);
            ++records;
        } else if (type == "LINK") {
            std::string from;
            std::string to;
            if (!(in >> from >> to)) break;
            session_.graph().addPage(from);
            session_.graph().addPage(to);
            session_.graph().addLink(from, to);
            ++records;
        } else {
            std::string remainder;
            std::getline(in, remainder);
        }
    }
    out << "Dataset loaded: " << records << " records, history " << session_.history().size()
        << ", pages " << session_.graph().pageCount() << ", links " << session_.graph().linkCount()
        << '\n';
    return records;
}

void Cli::run() {
    std::cout << "CS 216L P18 - Browser History and Cache Simulator\n";
    if (store_.load(session_)) {
        std::cout << "Loaded previous state from " << store_.path() << '\n';
    }

    bool running = true;
    while (running) {
        printMenu();
        std::cout << "> ";
        std::string line;
        if (!std::getline(std::cin, line)) break;

        long long choice = -1;
        if (!parseLongLong(line, choice)) {
            std::cout << "Invalid choice, enter a menu number.\n";
            continue;
        }

        std::string page;
        bool hit = false;
        switch ((int)choice) {
            case 0:
                running = false;
                break;
            case 1:
                handleOpen(std::cout);
                break;
            case 2:
                if (session_.back(page, hit)) printPageResult(page, hit);
                else std::cout << "No older page.\n";
                break;
            case 3:
                if (session_.forward(page, hit)) printPageResult(page, hit);
                else std::cout << "No newer page.\n";
                break;
            case 4: {
                std::string url = promptLine("URL (blank for about:blank): ");
                if (!url.empty() && !validUrlToken(url)) {
                    std::cout << "Invalid URL.\n";
                    break;
                }
                if (session_.newTab(url, page, hit)) {
                    std::cout << "Opened new tab [" << session_.tabCount() << " tabs]: "
                              << session_.activeUrl() << '\n';
                    if (!url.empty()) printPageResult(page, hit);
                } else {
                    std::cout << "Could not open tab.\n";
                }
                break;
            }
            case 5:
                if (session_.nextTab()) std::cout << "Active tab: " << session_.activeUrl() << '\n';
                else std::cout << "Only one tab open.\n";
                break;
            case 6:
                if (session_.previousTab()) std::cout << "Active tab: " << session_.activeUrl() << '\n';
                else std::cout << "Only one tab open.\n";
                break;
            case 7:
                if (session_.closeTab()) std::cout << "Closed current tab.\n";
                else std::cout << "Cannot close the last tab.\n";
                break;
            case 8:
                listTabs(std::cout);
                break;
            case 9: {
                std::string url = promptLine("URL to search: ");
                long long time = 0;
                if (session_.history().searchByUrl(url, time)) {
                    std::cout << "Found latest visit at time " << time << '\n';
                } else {
                    std::cout << "URL not found in history.\n";
                }
                break;
            }
            case 10:
                showHistory(std::cout);
                break;
            case 11:
                handleRangeDelete(std::cout);
                break;
            case 12:
                handleAddLink(std::cout);
                break;
            case 13:
                handleCrawl(std::cout);
                break;
            case 14:
                std::cout << "Pages by incoming links:\n";
                session_.graph().printByIncoming(std::cout);
                break;
            case 15:
                showCache(std::cout);
                break;
            case 16:
                session_.cache().clear();
                session_.cache().resetStats();
                std::cout << "Cache cleared.\n";
                break;
            case 17: {
                std::string path = promptLine("Dataset path [data/dataset.txt]: ");
                if (path.empty()) path = "data/dataset.txt";
                loadDataset(path, std::cout);
                break;
            }
            case 18:
                if (store_.save(session_)) std::cout << "State saved to " << store_.path() << '\n';
                else std::cout << "Could not save state.\n";
                break;
            case 19:
                if (store_.load(session_)) std::cout << "State loaded from " << store_.path() << '\n';
                else std::cout << "Could not load state.\n";
                break;
            default:
                std::cout << "Unknown option " << choice << ".\n";
                break;
        }
    }

    if (store_.save(session_)) {
        std::cout << "State saved on exit to " << store_.path() << '\n';
    }
}

}  // namespace browser
