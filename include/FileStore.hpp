#pragma once

#include <string>

#include "BrowserSession.hpp"

namespace browser {

// Saves and loads the whole session in a small text format.
class FileStore {
public:
    explicit FileStore(const std::string& path);
    ~FileStore();

    FileStore(const FileStore&) = delete;
    FileStore& operator=(const FileStore&) = delete;

    bool save(const BrowserSession& session) const;
    bool load(BrowserSession& session) const;

    const std::string& path() const { return path_; }

private:
    std::string path_;
};

}  // namespace browser
