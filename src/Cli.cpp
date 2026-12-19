#include "Cli.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>

namespace browser {

namespace {

const char* style(const char* code) {
    static const bool enabled = std::getenv("NO_COLOR") == nullptr;
    return enabled ? code : "";
}

void printError(std::ostream& out, const std::string& message) {
    out << style("\033[1;31m") << message << style("\033[0m") << '\n';
}

void printSuccess(std::ostream& out, const std::string& message) {
    out << style("\033[1;32m") << message << style("\033[0m") << '\n';
}

void printInfo(std::ostream& out, const std::string& message) {
    out << style("\033[1;36m") << message << style("\033[0m") << '\n';
}

void printMenuSection(const char* title) {
    std::cout << style("\033[1;33m") << ' ' << title << style("\033[0m") << '\n';
}

void printMenuOption(int number, const char* label) {
    std::cout << ' ' << (number < 10 ? " " : "") << style("\033[1;32m") << number
              << style("\033[0m") << "  " << label << '\n';
}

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
    std::cout << style("\033[1;36m") << label << style("\033[0m");
    std::string line;
    if (!std::getline(std::cin, line)) return "";
    return trim(line);
}

void clearScreen() {
    std::cout << "\033[2J\033[H" << std::flush;
}

void printPageResult(const std::string& page, bool cacheHit) {
    if (cacheHit) {
        std::cout << style("\033[1;32m") << "[cache hit]  served from the LFU cache: ";
    } else {
        std::cout << style("\033[1;33m") << "[cache miss] loaded and stored in the cache: ";
    }
    std::cout << style("\033[0m") << page << '\n';
}

}  // namespace

Cli::Cli(int cacheCapacity, const std::string& statePath)
    : session_(cacheCapacity), store_(statePath) {}

Cli::~Cli() {}

void Cli::printStatus(std::ostream& out) const {
    out << style("\033[36m") << "\n-- current tab: " << session_.activeUrl()
        << "  |  tabs: " << session_.tabCount()
        << "  |  history: " << session_.history().size() << " visits"
        << "  |  cache: " << session_.cache().size() << '/' << session_.cache().capacity()
        << "  |  graph: " << session_.graph().pageCount() << " pages"
        << style("\033[0m") << '\n';
}

void Cli::printMenu() const {
    std::cout << style("\033[1;36m")
              << "\n===== Browser History and Cache Simulator (P18) =====\n"
              << style("\033[0m");
    printMenuSection("NAVIGATION");
    printMenuOption(1, "Open a page in this tab");
    printMenuOption(2, "Go back one page");
    printMenuOption(3, "Go forward one page");
    printMenuSection("TABS (circular list)");
    printMenuOption(4, "Open a new tab");
    printMenuOption(5, "Switch to the next tab");
    printMenuOption(6, "Switch to the previous tab");
    printMenuOption(7, "Close this tab");
    printMenuOption(8, "Show all tabs");
    printMenuSection("HISTORY (AVL tree + hash table)");
    printMenuOption(9, "Find when a page was last visited");
    printMenuOption(10, "Show every visit in time order");
    printMenuOption(11, "Delete visits between two times");
    printMenuSection("LINKS (directed graph)");
    printMenuOption(12, "Record a link from one page to another");
    printMenuOption(13, "Crawl links from a page, up to depth K");
    printMenuOption(14, "Rank pages by incoming links");
    printMenuSection("CACHE (LFU + min-heap)");
    printMenuOption(15, "Show cached pages and hit/miss stats");
    printMenuOption(16, "Empty the cache");
    printMenuSection("DATA");
    printMenuOption(17, "Load the 1,500 record test dataset");
    printMenuOption(18, "Save session to data/state.txt");
    printMenuOption(19, "Load session from data/state.txt");
    printMenuSection("HELP");
    printMenuOption(20, "Guided demo (explains every step)");
    printMenuOption(21, "How this program works");
    printMenuSection("CLEAR");
    printMenuOption(22, "Clear the screen (or type clear)");
    printMenuOption(0, "Save and exit");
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
    printInfo(out, "Tabs (" + std::to_string(count) + "):");
    if (count == 0) return;

    std::string* tabs = new std::string[count];
    int filled = session_.tabs().fillArray(tabs, count);
    for (int i = 0; i < filled; ++i) {
        if (i == active) {
            out << style("\033[1;32m") << "  * [" << i << "] " << tabs[i]
                << style("\033[0m") << '\n';
        } else {
            out << "    [" << i << "] " << tabs[i] << '\n';
        }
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
    printInfo(out, "History (" + std::to_string(count) + " visits, tree height " +
                       std::to_string(session_.history().height()) + "):");
    out << "  visit time   URL (use these times in option 11 to delete a range)\n";
    for (int i = 0; i < count; ++i) {
        out << "  " << visits[i].time << "  " << visits[i].url << '\n';
    }
    delete[] visits;
}

void Cli::showCache(std::ostream& out) const {
    int count = 0;
    LfuCache::CacheInfo* entries = session_.cache().snapshot(count);
    printInfo(out, "Cache " + std::to_string(session_.cache().size()) + '/' +
                       std::to_string(session_.cache().capacity()) + "  hits " +
                       std::to_string(session_.cache().hits()) + "  misses " +
                       std::to_string(session_.cache().misses()) + "  evictions " +
                       std::to_string(session_.cache().evictions()) +
                       "  (least used page is evicted first)");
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
        printError(out, "Invalid URL, expected a non empty value without spaces.");
        return;
    }

    std::string page;
    bool hit = false;
    if (session_.openUrl(url, page, hit)) printPageResult(page, hit);
    else printError(out, "Could not open URL.");
}

void Cli::handleRangeDelete(std::ostream& out) {
    std::string fromText = promptLine("Start visit time (printed by option 10): ");
    std::string toText = promptLine("End visit time: ");
    long long from = 0;
    long long to = 0;
    if (!parseLongLong(fromText, from) || !parseLongLong(toText, to)) {
        printError(out, "Invalid time range, numbers expected.");
        return;
    }
    int removed = session_.history().deleteRange(from, to);
    printSuccess(out, "Removed " + std::to_string(removed) + " history visits.");
}

void Cli::handleAddLink(std::ostream& out) {
    std::string from = promptLine("Page that contains the link: ");
    std::string to = promptLine("Page it links to: ");
    if (!validUrlToken(from) || !validUrlToken(to)) {
        printError(out, "Invalid page URL.");
        return;
    }
    session_.graph().addPage(from);
    session_.graph().addPage(to);
    if (session_.graph().addLink(from, to)) printSuccess(out, "Link added.");
    else printInfo(out, "Link already exists.");
}

void Cli::handleCrawl(std::ostream& out) {
    std::string start = promptLine("Page to start crawling from: ");
    std::string depthText = promptLine("How many links deep? K = ");
    long long depth = 0;
    if (!validUrlToken(start) || !parseLongLong(depthText, depth) || depth < 0 || depth > 50) {
        printError(out, "Invalid crawl input.");
        return;
    }
    if (!session_.graph().hasPage(start)) {
        printError(out, "Page not in graph.");
        return;
    }
    printInfo(out, "BFS crawl up to depth " + std::to_string(depth) + ":");
    int visited = session_.graph().crawlBfs(start, (int)depth, out);
    printSuccess(out, "Visited " + std::to_string(visited) + " pages.");
}

int Cli::loadDataset(const std::string& path, std::ostream& out) {
    std::ifstream in(path.c_str());
    if (!in.is_open()) {
        printError(out, "Could not open dataset file: " + path);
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
    printSuccess(out, "Dataset loaded: " + std::to_string(records) + " records, history " +
                          std::to_string(session_.history().size()) + ", pages " +
                          std::to_string(session_.graph().pageCount()) + ", links " +
                          std::to_string(session_.graph().linkCount()));
    printInfo(out, "Try options 9-14 on this data, or 10 to see the visits.");
    return records;
}

void Cli::run() {
    clearScreen();
    std::cout << style("\033[1;36m") << "CS 216L P18 - Browser History and Cache Simulator\n"
              << style("\033[0m")
              << "Open pages, go back and forward, manage tabs, search history,\n"
              << "crawl page links and watch the LFU cache work.\n"
              << "New here? Choose 20 for a guided demo, or 21 for an explanation.\n";
    if (store_.load(session_)) {
        printSuccess(std::cout, "Loaded previous state from " + store_.path());
    }

    bool running = true;
    while (running) {
        printStatus(std::cout);
        printMenu();
        std::cout << style("\033[1;32m") << "> " << style("\033[0m");
        std::string line;
        if (!std::getline(std::cin, line)) break;

        if (trim(line) == "clear" || trim(line) == "cls") {
            clearScreen();
            continue;
        }

        long long choice = -1;
        if (!parseLongLong(line, choice)) {
            printError(std::cout, "Invalid choice, enter a menu number.");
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
                else printError(std::cout, "No older page.");
                break;
            case 3:
                if (session_.forward(page, hit)) printPageResult(page, hit);
                else printError(std::cout, "No newer page.");
                break;
            case 4: {
                std::string url = promptLine("URL for the new tab (Enter = blank tab): ");
                if (!url.empty() && !validUrlToken(url)) {
                    printError(std::cout, "Invalid URL.");
                    break;
                }
                if (session_.newTab(url, page, hit)) {
                    printSuccess(std::cout, "Opened new tab [" +
                                                std::to_string(session_.tabCount()) + " tabs]: " +
                                                session_.activeUrl());
                    if (!url.empty()) printPageResult(page, hit);
                } else {
                    printError(std::cout, "Could not open tab.");
                }
                break;
            }
            case 5:
                if (session_.nextTab()) printSuccess(std::cout, "Active tab: " + session_.activeUrl());
                else printError(std::cout, "Only one tab open.");
                break;
            case 6:
                if (session_.previousTab()) printSuccess(std::cout, "Active tab: " + session_.activeUrl());
                else printError(std::cout, "Only one tab open.");
                break;
            case 7:
                if (session_.closeTab()) printSuccess(std::cout, "Closed current tab.");
                else printError(std::cout, "Cannot close the last tab.");
                break;
            case 8:
                listTabs(std::cout);
                break;
            case 9: {
                std::string url = promptLine("URL to look up in history: ");
                long long time = 0;
                if (session_.history().searchByUrl(url, time)) {
                    printSuccess(std::cout, "Found latest visit at time " + std::to_string(time));
                } else {
                    printError(std::cout, "URL not found in history.");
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
                printInfo(std::cout, "Pages by incoming links:");
                session_.graph().printByIncoming(std::cout);
                break;
            case 15:
                showCache(std::cout);
                break;
            case 16:
                session_.cache().clear();
                session_.cache().resetStats();
                printSuccess(std::cout, "Cache cleared.");
                break;
            case 17: {
                std::string path = promptLine("Dataset file (Enter = data/dataset.txt): ");
                if (path.empty()) path = "data/dataset.txt";
                loadDataset(path, std::cout);
                break;
            }
            case 18:
                if (store_.save(session_))
                    printSuccess(std::cout, "State saved to " + store_.path());
                else printError(std::cout, "Could not save state.");
                break;
            case 19:
                if (store_.load(session_))
                    printSuccess(std::cout, "State loaded from " + store_.path());
                else printError(std::cout, "Could not load state.");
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
                printError(std::cout, "Unknown option " + std::to_string(choice) + ".");
                break;
        }
    }

    if (store_.save(session_)) {
        printSuccess(std::cout, "State saved on exit to " + store_.path());
    }
}

}  // namespace browser
