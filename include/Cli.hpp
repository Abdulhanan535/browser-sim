#pragma once

#include <iostream>
#include <string>

#include "BrowserSession.hpp"
#include "FileStore.hpp"

using namespace std;

namespace browser {

class Cli {
public:
    Cli(int cacheCapacity, const string& statePath);
    ~Cli();

    Cli(const Cli&) = delete;
    Cli& operator=(const Cli&) = delete;

    void run();

private:
    void printMenu() const;
    void printStatus(ostream& out) const;
    void printGuide(ostream& out) const;
    void runGuidedDemo();
    void listTabs(ostream& out) const;
    void showHistory(ostream& out) const;
    void showCache(ostream& out) const;
    void handleOpen(ostream& out);
    void handleRangeDelete(ostream& out);
    void handleAddLink(ostream& out);
    void handleCrawl(ostream& out);
    int loadDataset(const string& path, ostream& out);

    BrowserSession session_;
    FileStore store_;
};

}  // namespace browser
