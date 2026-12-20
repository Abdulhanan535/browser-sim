#pragma once

#include <string>

#include "BrowserSession.hpp"

using namespace std;

namespace browser {

// Saves and loads the whole session in a small text format.
class FileStore {
public:
    explicit FileStore(const string& path);
    ~FileStore();

    FileStore(const FileStore&) = delete;
    FileStore& operator=(const FileStore&) = delete;

    bool save(const BrowserSession& session) const;
    bool load(BrowserSession& session) const;

    const string& path() const { return path_; }

private:
    string path_;
};

}  // namespace browser
