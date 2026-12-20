#include "Cli.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>

using namespace std;

namespace browser {

namespace {

const char* style(const char* code) {
    static const bool enabled = getenv("NO_COLOR") == nullptr;
    return enabled ? code : "";
}

void printError(ostream& out, const string& message) {
    out << style("\033[1;31m") << message << style("\033[0m") << '\n';
}

void printSuccess(ostream& out, const string& message) {
    out << style("\033[1;32m") << message << style("\033[0m") << '\n';
}

void printInfo(ostream& out, const string& message) {
    out << style("\033[1;36m") << message << style("\033[0m") << '\n';
}

void printMenuSection(const char* title) {
    cout << style("\033[1;33m") << ' ' << title << style("\033[0m") << '\n';
}

void printMenuOption(int number, const char* label) {
    cout << ' ' << (number < 10 ? " " : "") << style("\033[1;32m") << number
              << style("\033[0m") << "  " << label << '\n';
}

bool isSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

string trim(const string& text) {
    int begin = 0;
    int end = (int)text.size();
    while (begin < end && isSpace(text[begin])) ++begin;
    while (end > begin && isSpace(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

bool parseLongLong(const string& text, long long& value) {
    string clean = trim(text);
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

bool validUrlToken(const string& url) {
    if (url.empty()) return false;
    for (int i = 0; i < (int)url.size(); ++i) {
        if (isSpace(url[i])) return false;
    }
    return true;
}

string promptLine(const string& label) {
    cout << style("\033[1;36m") << label << style("\033[0m");
    string line;
    if (!getline(cin, line)) return "";
    return trim(line);
}

void clearScreen() {
    cout << "\033[2J\033[H" << flush;
}

void printPageResult(const string& page, bool cacheHit) {
    if (cacheHit) {
        cout << style("\033[1;32m") << "[cache hit]  served from the LFU cache: ";
    } else {
        cout << style("\033[1;33m") << "[cache miss] loaded and stored in the cache: ";
    }
    cout << style("\033[0m") << page << '\n';
}

}  // namespace

Cli::Cli(int cacheCapacity, const string& statePath)
    : session_(cacheCapacity), store_(statePath) {}

Cli::~Cli() {}

void Cli::printStatus(ostream& out) const {
    out << style("\033[36m") << "\n-- current tab: " << session_.activeUrl()
        << "  |  tabs: " << session_.tabCount()
        << "  |  history: " << session_.history().size() << " visits"
        << "  |  cache: " << session_.cache().size() << '/' << session_.cache().capacity()
        << "  |  graph: " << session_.graph().pageCount() << " pages"
        << style("\033[0m") << '\n';
}

void Cli::printMenu() const {
    cout << style("\033[1;36m")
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

void Cli::printGuide(ostream& out) const {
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
    cout << "\n--- GUIDED DEMO: follow the comments ---\n";
    string page;
    bool hit = false;

    cout << "\n1) Open three pages. Every open records a visit and caches the page.\n";
    session_.openUrl("https://demo.example.com/home", page, hit);
    printPageResult(page, hit);
    session_.openUrl("https://demo.example.com/docs", page, hit);
    printPageResult(page, hit);
    session_.openUrl("https://demo.example.com/about", page, hit);
    printPageResult(page, hit);

    cout << "\n2) Go back twice. The pages you leave go onto the forward stack.\n";
    session_.back(page, hit);
    printPageResult(page, hit);
    session_.back(page, hit);
    printPageResult(page, hit);

    cout << "\n3) Open a new page now. This clears the forward stack.\n";
    session_.openUrl("https://demo.example.com/blog", page, hit);
    printPageResult(page, hit);
    if (!session_.forward(page, hit)) cout << "Forward is empty, as expected.\n";

    cout << "\n4) Open a second tab. Tabs are a circular list.\n";
    session_.newTab("https://demo.example.com/news", page, hit);
    printPageResult(page, hit);
    listTabs(cout);
    session_.nextTab();
    cout << "Next tab wraps to: " << session_.activeUrl() << '\n';

    cout << "\n5) Link the pages, then crawl the graph with BFS.\n";
    session_.graph().addPage("https://demo.example.com/home");
    session_.graph().addPage("https://demo.example.com/docs");
    session_.graph().addPage("https://demo.example.com/about");
    session_.graph().addLink("https://demo.example.com/home", "https://demo.example.com/docs");
    session_.graph().addLink("https://demo.example.com/docs", "https://demo.example.com/about");
    session_.graph().addLink("https://demo.example.com/about", "https://demo.example.com/home");
    session_.graph().crawlBfs("https://demo.example.com/home", 2, cout);
    cout << "Ranking by incoming links:\n";
    session_.graph().printByIncoming(cout);

    cout << "\n6) The cache keeps the most frequently used pages.\n";
    showCache(cout);

    cout << "\n7) Look up the last visit of a page through the hash table.\n";
    long long time = 0;
    if (session_.history().searchByUrl("https://demo.example.com/docs", time)) {
        cout << "https://demo.example.com/docs was last visited at " << time << '\n';
    }

    cout << "\n--- DEMO END ---\n"
              << "Try option 17 to load the big dataset, then options 9 to 15.\n";
}

void Cli::listTabs(ostream& out) const {
    int count = session_.tabs().size();
    int active = session_.tabs().cursorIndex();
    printInfo(out, "Tabs (" + to_string(count) + "):");
    if (count == 0) return;

    string* tabs = new string[count];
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

void Cli::showHistory(ostream& out) const {
    int count = 0;
    AVLTree::Visit* visits = session_.history().snapshot(count);
    if (count == 0) {
        out << "History is empty.\n";
        delete[] visits;
        return;
    }
    printInfo(out, "History (" + to_string(count) + " visits, tree height " +
                       to_string(session_.history().height()) + "):");
    out << "  visit time   URL (use these times in option 11 to delete a range)\n";
    for (int i = 0; i < count; ++i) {
        out << "  " << visits[i].time << "  " << visits[i].url << '\n';
    }
    delete[] visits;
}

void Cli::showCache(ostream& out) const {
    int count = 0;
    LfuCache::CacheInfo* entries = session_.cache().snapshot(count);
    printInfo(out, "Cache " + to_string(session_.cache().size()) + '/' +
                       to_string(session_.cache().capacity()) + "  hits " +
                       to_string(session_.cache().hits()) + "  misses " +
                       to_string(session_.cache().misses()) + "  evictions " +
                       to_string(session_.cache().evictions()) +
                       "  (least used page is evicted first)");
    for (int i = 0; i < count; ++i) {
        out << "  " << entries[i].url << "  freq " << entries[i].frequency
            << "  lastUsed " << entries[i].lastUsed << "  [" << entries[i].content << "]\n";
    }
    delete[] entries;
    if (count == 0) out << "  (cache empty)\n";
}

void Cli::handleOpen(ostream& out) {
    string url = promptLine("URL to open (example: https://example.com/page1): ");
    if (!validUrlToken(url)) {
        printError(out, "Invalid URL, expected a non empty value without spaces.");
        return;
    }

    string page;
    bool hit = false;
    if (session_.openUrl(url, page, hit)) printPageResult(page, hit);
    else printError(out, "Could not open URL.");
}

void Cli::handleRangeDelete(ostream& out) {
    string fromText = promptLine("Start visit time (printed by option 10): ");
    string toText = promptLine("End visit time: ");
    long long from = 0;
    long long to = 0;
    if (!parseLongLong(fromText, from) || !parseLongLong(toText, to)) {
        printError(out, "Invalid time range, numbers expected.");
        return;
    }
    int removed = session_.history().deleteRange(from, to);
    printSuccess(out, "Removed " + to_string(removed) + " history visits.");
}

void Cli::handleAddLink(ostream& out) {
    string from = promptLine("Page that contains the link: ");
    string to = promptLine("Page it links to: ");
    if (!validUrlToken(from) || !validUrlToken(to)) {
        printError(out, "Invalid page URL.");
        return;
    }
    session_.graph().addPage(from);
    session_.graph().addPage(to);
    if (session_.graph().addLink(from, to)) printSuccess(out, "Link added.");
    else printInfo(out, "Link already exists.");
}

void Cli::handleCrawl(ostream& out) {
    string start = promptLine("Page to start crawling from: ");
    string depthText = promptLine("How many links deep? K = ");
    long long depth = 0;
    if (!validUrlToken(start) || !parseLongLong(depthText, depth) || depth < 0 || depth > 50) {
        printError(out, "Invalid crawl input.");
        return;
    }
    if (!session_.graph().hasPage(start)) {
        printError(out, "Page not in graph.");
        return;
    }
    printInfo(out, "BFS crawl up to depth " + to_string(depth) + ":");
    int visited = session_.graph().crawlBfs(start, (int)depth, out);
    printSuccess(out, "Visited " + to_string(visited) + " pages.");
}

int Cli::loadDataset(const string& path, ostream& out) {
    ifstream in(path.c_str());
    if (!in.is_open()) {
        printError(out, "Could not open dataset file: " + path);
        return -1;
    }

    int records = 0;
    string type;
    while (in >> type) {
        if (type == "VISIT") {
            long long time = 0;
            string url;
            if (!(in >> time >> url)) break;
            session_.history().importVisit(time, url);
            session_.graph().addPage(url);
            ++records;
        } else if (type == "LINK") {
            string from;
            string to;
            if (!(in >> from >> to)) break;
            session_.graph().addPage(from);
            session_.graph().addPage(to);
            session_.graph().addLink(from, to);
            ++records;
        } else {
            string remainder;
            getline(in, remainder);
        }
    }
    printSuccess(out, "Dataset loaded: " + to_string(records) + " records, history " +
                          to_string(session_.history().size()) + ", pages " +
                          to_string(session_.graph().pageCount()) + ", links " +
                          to_string(session_.graph().linkCount()));
    printInfo(out, "Try options 9-14 on this data, or 10 to see the visits.");
    return records;
}

void Cli::run() {
    clearScreen();
    cout << style("\033[1;36m") << "CS 216L P18 - Browser History and Cache Simulator\n"
              << style("\033[0m")
              << "Open pages, go back and forward, manage tabs, search history,\n"
              << "crawl page links and watch the LFU cache work.\n"
              << "New here? Choose 20 for a guided demo, or 21 for an explanation.\n";
    if (store_.load(session_)) {
        printSuccess(cout, "Loaded previous state from " + store_.path());
    }

    bool running = true;
    while (running) {
        printStatus(cout);
        printMenu();
        cout << style("\033[1;32m") << "> " << style("\033[0m");
        string line;
        if (!getline(cin, line)) break;

        if (trim(line) == "clear" || trim(line) == "cls") {
            clearScreen();
            continue;
        }

        long long choice = -1;
        if (!parseLongLong(line, choice)) {
            printError(cout, "Invalid choice, enter a menu number.");
            continue;
        }

        string page;
        bool hit = false;
        switch ((int)choice) {
            case 0:
                running = false;
                break;
            case 1:
                handleOpen(cout);
                break;
            case 2:
                if (session_.back(page, hit)) printPageResult(page, hit);
                else printError(cout, "No older page.");
                break;
            case 3:
                if (session_.forward(page, hit)) printPageResult(page, hit);
                else printError(cout, "No newer page.");
                break;
            case 4: {
                string url = promptLine("URL for the new tab (Enter = blank tab): ");
                if (!url.empty() && !validUrlToken(url)) {
                    printError(cout, "Invalid URL.");
                    break;
                }
                if (session_.newTab(url, page, hit)) {
                    printSuccess(cout, "Opened new tab [" +
                                                to_string(session_.tabCount()) + " tabs]: " +
                                                session_.activeUrl());
                    if (!url.empty()) printPageResult(page, hit);
                } else {
                    printError(cout, "Could not open tab.");
                }
                break;
            }
            case 5:
                if (session_.nextTab()) printSuccess(cout, "Active tab: " + session_.activeUrl());
                else printError(cout, "Only one tab open.");
                break;
            case 6:
                if (session_.previousTab()) printSuccess(cout, "Active tab: " + session_.activeUrl());
                else printError(cout, "Only one tab open.");
                break;
            case 7:
                if (session_.closeTab()) printSuccess(cout, "Closed current tab.");
                else printError(cout, "Cannot close the last tab.");
                break;
            case 8:
                listTabs(cout);
                break;
            case 9: {
                string url = promptLine("URL to look up in history: ");
                long long time = 0;
                if (session_.history().searchByUrl(url, time)) {
                    printSuccess(cout, "Found latest visit at time " + to_string(time));
                } else {
                    printError(cout, "URL not found in history.");
                }
                break;
            }
            case 10:
                showHistory(cout);
                break;
            case 11:
                handleRangeDelete(cout);
                break;
            case 12:
                handleAddLink(cout);
                break;
            case 13:
                handleCrawl(cout);
                break;
            case 14:
                printInfo(cout, "Pages by incoming links:");
                session_.graph().printByIncoming(cout);
                break;
            case 15:
                showCache(cout);
                break;
            case 16:
                session_.cache().clear();
                session_.cache().resetStats();
                printSuccess(cout, "Cache cleared.");
                break;
            case 17: {
                string path = promptLine("Dataset file (Enter = data/dataset.txt): ");
                if (path.empty()) path = "data/dataset.txt";
                loadDataset(path, cout);
                break;
            }
            case 18:
                if (store_.save(session_))
                    printSuccess(cout, "State saved to " + store_.path());
                else printError(cout, "Could not save state.");
                break;
            case 19:
                if (store_.load(session_))
                    printSuccess(cout, "State loaded from " + store_.path());
                else printError(cout, "Could not load state.");
                break;
            case 20:
                runGuidedDemo();
                break;
            case 21:
                printGuide(cout);
                break;
            case 22:
                clearScreen();
                break;
            default:
                printError(cout, "Unknown option " + to_string(choice) + ".");
                break;
        }
    }

    if (store_.save(session_)) {
        printSuccess(cout, "State saved on exit to " + store_.path());
    }
}

}  // namespace browser
