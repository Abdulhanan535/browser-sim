#pragma once

#include <iostream>
#include <string>

#include "HashTable.hpp"

using namespace std;

namespace browser {

// Directed page link graph. Vertices are pages, edges are links.
class Graph {
public:
    struct EdgeRecord {
        string from;
        string to;
    };

    Graph();
    ~Graph();

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    bool addPage(const string& url);
    bool addLink(const string& from, const string& to);
    bool hasPage(const string& url) const;

    int crawlBfs(const string& startUrl, int maxDepth, ostream& out) const;
    void printByIncoming(ostream& out) const;

    string* listPages(int& countOut) const;
    EdgeRecord* listLinks(int& countOut) const;

    int pageCount() const { return pageCount_; }
    int linkCount() const { return linkCount_; }
    int incomingLinks(const string& url) const;
    void clear();

private:
    struct Edge {
        int to;
        Edge* next;
    };
    struct Vertex {
        string url;
        Edge* edges;
        int inDegree;
    };

    int indexOf(const string& url) const;
    void growVertices();
    void clearEdges();

    Vertex* vertices_;
    int pageCount_;
    int vertexCapacity_;
    int linkCount_;
    HashTable<int> index_;
};

}  // namespace browser
