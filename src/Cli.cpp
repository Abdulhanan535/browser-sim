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

void clearScreen() {
    std::cout << "\033[2J\033[H" << std::flush;
}

void printPageResult(const std::string& page, bool cacheHit) {
    std::cout << (cacheHit ? "[cache hit]  served from the LFU cache: "
                           : "[cache miss] loaded and stored in the cache: ")
              << page << '\n';
}

}  // namespace

Cli::Cli(int cacheCapacity, const std::string& statePath)
    : session_(cacheCapacity), store_(statePath) {}

Cli::~Cli() {}

void Cli::printStatus(std::ostream& out) const {
    out << "\n-- current tab: " << session_.activeUrl()
        << "  |  tabs: " << session_.tabCount()
        << "  |  history: " << session_.history().size() << " visits"
        << "  |  cache: " << session_.cache().size() << '/' << session_.cache().capacity()
        << "  |  graph: " << session_.graph().pageCount() << " pages\n";
}

void Cli::printMenu() const {
    std::cout << "\n===== Browser History and Cache Simulator (P18) =====\n"
              << " NAVIGATION\n"
              << "  1  Open a page in this tab\n"
              << "  2  Go back one page\n"
              << "  3  Go forward one page\n"
              << " TABS (circular list)\n"
              << "  4  Open a new tab\n"
              << "  5  Switch to the next tab\n"
              << "  6  Switch to the previous tab\n"
              << "  7  Close this tab\n"
              << "  8  Show all tabs\n"
              << " HISTORY (AVL tree + hash table)\n"
              << "  9  Find when a page was last visited\n"
              << " 10  Show every visit in time order\n"
              << " 11  Delete visits between two times\n"
              << " LINKS (directed graph)\n"
              << " 12  Record a link from one page to another\n"
              << " 13  Crawl links from a page, up to depth K\n"
              << " 14  Rank pages by incoming links\n"
              << " CACHE (LFU + min-heap)\n"
              << " 15  Show cached pages and hit/miss stats\n"
              << " 16  Empty the cache\n"
              << " DATA\n"
              << " 17  Load the 1,500 record test dataset\n"
              << " 18  Save session to data/state.txt\n"
              << " 19  Load session from data/state.txt\n"
              << " HELP\n"
              << " 20  Guided demo (explains every step)\n"
              << " 21  How this program works\n"
              << " CLEAR\n"
              << " 22  Clear the screen (or type clear)\n"
              << "  0  Save and exit\n";
}

void Cli::printGuide(std::ostream& out) const {
    out << "\nHow this program works\n"
        << "  Opening a page does three things: it records the visit in an AVL\n"
        << "  tree ordered by visit time, stores the page body in an LFU cache\n"
        << "  of fixed size, and adds the page to the link graph.\n"
        << "  Back and forward are two stacks. Opening a page after going back\n"
        << "  clears the forward stack, like a real browser.\n"
        << "  Tabs are a circular doubly linked list, so next and previous wrap\n"
        << "  around from the last tab to the first one.\n"
        << "  Option 9 looks a URL up in the hash table, option 10 walks the AVL\n"
        << "  tree, and option 11 deletes visits in a time range. Use the times\n"
        << "  printed by option 10 as the range values.\n"
        << "  Option 12 adds graph edges. Option 13 runs BFS from a page up to\n"
        << "  depth K. Option 14 sorts pages by how many pages link to them.\n"
        << "  Option 17 loads 1,500 generated records from data/dataset.txt.\n"
        << "  State is saved on exit and loaded automatically on the next run.\n";
}

void Cli::runGuidedDemo() {
    std::cout << "\n--- GUIDED DEMO: follow the comments ---\n";
    std::string page;
    bool hit = false;

    std::cout << "\n1) Open three pages. Every open records a visit and caches the page.\n";
    session_.openUrl("https://demo.example.com/home", page, hit);
    printPageResult(page, hit);
    session_.openUrl("https://demo.example.com/docs", page, hit);
    printPageResult(page, hit);
    session_.openUrl("https://demo.example.com/about", page, hit);
    printPageResult(page, hit);

    std::cout << "\n2) Go back twice. The pages you leave go onto the forward stack.\n";
    session_.back(page, hit);
    printPageResult(page, hit);
    session_.back(page, hit);
    printPageResult(page, hit);

    std::cout << "\n3) Open a new page now. This clears the forward stack.\n";
    session_.openUrl("https://demo.example.com/blog", page, hit);
    printPageResult(page, hit);
    if (!session_.forward(page, hit)) std::cout << "Forward is empty, as expected.\n";

    std::cout << "\n4) Open a second tab. Tabs are a circular list.\n";
    session_.newTab("https://demo.example.com/news", page, hit);
    printPageResult(page, hit);
    listTabs(std::cout);
    session_.nextTab();
    std::cout << "Next tab wraps to: " << session_.activeUrl() << '\n';

    std::cout << "\n5) Link the pages, then crawl the graph with BFS.\n";
    session_.graph().addPage("https://demo.example.com/home");
    session_.graph().addPage("https://demo.example.com/docs");
    session_.graph().addPage("https://demo.example.com/about");
    session_.graph().addLink("https://demo.example.com/home", "https://demo.example.com/docs");
    session_.graph().addLink("https://demo.example.com/docs", "https://demo.example.com/about");
    session_.graph().addLink("https://demo.example.com/about", "https://demo.example.com/home");
    session_.graph().crawlBfs("https://demo.example.com/home", 2, std::cout);
    std::cout << "Ranking by incoming links:\n";
    session_.graph().printByIncoming(std::cout);

    std::cout << "\n6) The cache keeps the most frequently used pages.\n";
    showCache(std::cout);

    std::cout << "\n7) Look up the last visit of a page through the hash table.\n";
    long long time = 0;
    if (session_.history().searchByUrl("https://demo.example.com/docs", time)) {
        std::cout << "https://demo.example.com/docs was last visited at " << time << '\n';
    }

    std::cout << "\n--- DEMO END ---\n"
              << "Try option 17 to load the big dataset, then options 9 to 15.\n";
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
    out << "History (" << count << " visits, tree height " << session_.history().height()
        << "):\n"
        << "  visit time   URL (use these times in option 11 to delete a range)\n";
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
        << "  evictions " << session_.cache().evictions()
        << "  (least used page is evicted first)\n";
    for (int i = 0; i < count; ++i) {
        out << "  " << entries[i].url << "  freq " << entries[i].frequency
            << "  lastUsed " << entries[i].lastUsed << "  [" << entries[i].content << "]\n";
    }
    delete[] entries;
    if (count == 0) out << "  (cache empty)\n";
}

void Cli::handleOpen(std::ostream& out) {
    std::string url = promptLine("URL to open (example: https://example.com/page1): ");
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
    std::string fromText = promptLine("Start visit time (printed by option 10): ");
    std::string toText = promptLine("End visit time: ");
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
    std::string from = promptLine("Page that contains the link: ");
    std::string to = promptLine("Page it links to: ");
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
    std::string start = promptLine("Page to start crawling from: ");
    std::string depthText = promptLine("How many links deep? K = ");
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
        << "\nTry options 9-14 on this data, or 10 to see the visits.\n";
    return records;
}

void Cli::run() {
    clearScreen();
    std::cout << "CS 216L P18 - Browser History and Cache Simulator\n"
              << "Open pages, go back and forward, manage tabs, search history,\n"
              << "crawl page links and watch the LFU cache work.\n"
              << "New here? Choose 20 for a guided demo, or 21 for an explanation.\n";
    if (store_.load(session_)) {
        std::cout << "Loaded previous state from " << store_.path() << '\n';
    }

    bool running = true;
    while (running) {
        printStatus(std::cout);
        printMenu();
        std::cout << "> ";
        std::string line;
        if (!std::getline(std::cin, line)) break;

        if (trim(line) == "clear" || trim(line) == "cls") {
            clearScreen();
            continue;
        }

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
                std::string url = promptLine("URL for the new tab (Enter = blank tab): ");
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
                std::string url = promptLine("URL to look up in history: ");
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
                std::string path = promptLine("Dataset file (Enter = data/dataset.txt): ");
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
            case 20:
                runGuidedDemo();
                break;
            case 21:
                printGuide(std::cout);
                break;
            case 22:
                clearScreen();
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
