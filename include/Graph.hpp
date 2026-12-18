#pragma once

#include <iostream>
#include <string>

#include "HashTable.hpp"

namespace browser {

// Directed page link graph. Vertices are pages, edges are links.
class Graph {
public:
    struct EdgeRecord {
        std::string from;
        std::string to;
    };

    Graph();
    ~Graph();

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    bool addPage(const std::string& url);
    bool addLink(const std::string& from, const std::string& to);
    bool hasPage(const std::string& url) const;

    int crawlBfs(const std::string& startUrl, int maxDepth, std::ostream& out) const;
    void printByIncoming(std::ostream& out) const;

    std::string* listPages(int& countOut) const;
    EdgeRecord* listLinks(int& countOut) const;

    int pageCount() const { return pageCount_; }
    int linkCount() const { return linkCount_; }
    int incomingLinks(const std::string& url) const;
    void clear();

private:
    struct Edge {
        int to;
        Edge* next;
    };
    struct Vertex {
        std::string url;
        Edge* edges;
        int inDegree;
    };

    int indexOf(const std::string& url) const;
    void growVertices();
    void clearEdges();

    Vertex* vertices_;
    int pageCount_;
    int vertexCapacity_;
    int linkCount_;
    HashTable<int> index_;
};

}  // namespace browser
