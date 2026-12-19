#pragma once

#include <iostream>
#include <string>

#include "BrowserSession.hpp"
#include "FileStore.hpp"

namespace browser {

class Cli {
public:
    Cli(int cacheCapacity, const std::string& statePath);
    ~Cli();

    Cli(const Cli&) = delete;
    Cli& operator=(const Cli&) = delete;

    void run();

private:
    void printMenu() const;
    void printStatus(std::ostream& out) const;
    void printGuide(std::ostream& out) const;
    void runGuidedDemo();
    void listTabs(std::ostream& out) const;
    void showHistory(std::ostream& out) const;
    void showCache(std::ostream& out) const;
    void handleOpen(std::ostream& out);
    void handleRangeDelete(std::ostream& out);
    void handleAddLink(std::ostream& out);
    void handleCrawl(std::ostream& out);
    int loadDataset(const std::string& path, std::ostream& out);

    BrowserSession session_;
    FileStore store_;
};

}  // namespace browser
