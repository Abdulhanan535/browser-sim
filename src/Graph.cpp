#include "Graph.hpp"

#include "Queue.hpp"

namespace browser {

Graph::Graph()
    : vertices_(nullptr), pageCount_(0), vertexCapacity_(16), linkCount_(0), index_(101) {
    vertices_ = new Vertex[vertexCapacity_];
}

Graph::~Graph() {
    clearEdges();
    delete[] vertices_;
}

void Graph::clearEdges() {
    for (int i = 0; i < pageCount_; ++i) {
        Edge* edge = vertices_[i].edges;
        while (edge != nullptr) {
            Edge* next = edge->next;
            delete edge;
            edge = next;
        }
        vertices_[i].edges = nullptr;
        vertices_[i].inDegree = 0;
    }
    linkCount_ = 0;
}

void Graph::growVertices() {
    int newCapacity = vertexCapacity_ * 2;
    Vertex* fresh = new Vertex[newCapacity];
    for (int i = 0; i < pageCount_; ++i) fresh[i] = vertices_[i];
    delete[] vertices_;
    vertices_ = fresh;
    vertexCapacity_ = newCapacity;
}

int Graph::indexOf(const std::string& url) const {
    int index = -1;
    if (!index_.find(url, index)) return -1;
    return index;
}

bool Graph::hasPage(const std::string& url) const {
    return index_.contains(url);
}

bool Graph::addPage(const std::string& url) {
    if (url.empty() || index_.contains(url)) return false;
    if (pageCount_ == vertexCapacity_) growVertices();

    Vertex& vertex = vertices_[pageCount_];
    vertex.url = url;
    vertex.edges = nullptr;
    vertex.inDegree = 0;
    index_.insert(url, pageCount_);
    ++pageCount_;
    return true;
}

bool Graph::addLink(const std::string& from, const std::string& to) {
    int fromIndex = indexOf(from);
    int toIndex = indexOf(to);
    if (fromIndex < 0 || toIndex < 0) return false;

    for (Edge* edge = vertices_[fromIndex].edges; edge != nullptr; edge = edge->next) {
        if (edge->to == toIndex) return false;
    }

    Edge* edge = new Edge{toIndex, vertices_[fromIndex].edges};
    vertices_[fromIndex].edges = edge;
    ++vertices_[toIndex].inDegree;
    ++linkCount_;
    return true;
}

int Graph::incomingLinks(const std::string& url) const {
    int index = indexOf(url);
    return index < 0 ? 0 : vertices_[index].inDegree;
}

int Graph::crawlBfs(const std::string& startUrl, int maxDepth, std::ostream& out) const {
    int start = indexOf(startUrl);
    if (start < 0 || maxDepth < 0 || pageCount_ == 0) return 0;

    bool* visited = new bool[pageCount_];
    int* depth = new int[pageCount_];
    for (int i = 0; i < pageCount_; ++i) {
        visited[i] = false;
        depth[i] = 0;
    }

    Queue<int> queue;
    visited[start] = true;
    depth[start] = 0;
    queue.push(start);
    int seen = 0;

    while (!queue.empty()) {
        int current = 0;
        queue.pop(current);
        out << "  depth " << depth[current] << ": " << vertices_[current].url << '\n';
        ++seen;

        if (depth[current] >= maxDepth) continue;
        for (Edge* edge = vertices_[current].edges; edge != nullptr; edge = edge->next) {
            if (visited[edge->to]) continue;
            visited[edge->to] = true;
            depth[edge->to] = depth[current] + 1;
            queue.push(edge->to);
        }
    }

    delete[] visited;
    delete[] depth;
    return seen;
}

void Graph::printByIncoming(std::ostream& out) const {
    if (pageCount_ == 0) {
        out << "  (no pages)\n";
        return;
    }

    int* order = new int[pageCount_];
    for (int i = 0; i < pageCount_; ++i) order[i] = i;

    for (int i = 0; i < pageCount_ - 1; ++i) {
        int best = i;
        for (int j = i + 1; j < pageCount_; ++j) {
            int left = vertices_[order[j]].inDegree;
            int right = vertices_[order[best]].inDegree;
            if (left > right || (left == right && vertices_[order[j]].url < vertices_[order[best]].url)) {
                best = j;
            }
        }
        int temp = order[i];
        order[i] = order[best];
        order[best] = temp;
    }

    for (int i = 0; i < pageCount_; ++i) {
        int v = order[i];
        out << "  " << vertices_[v].url << "  incoming: " << vertices_[v].inDegree << '\n';
    }
    delete[] order;
}

std::string* Graph::listPages(int& countOut) const {
    countOut = pageCount_;
    if (countOut == 0) return nullptr;
    std::string* out = new std::string[countOut];
    for (int i = 0; i < countOut; ++i) out[i] = vertices_[i].url;
    return out;
}

Graph::EdgeRecord* Graph::listLinks(int& countOut) const {
    countOut = linkCount_;
    if (countOut == 0) return nullptr;
    EdgeRecord* out = new EdgeRecord[countOut];
    int index = 0;
    for (int i = 0; i < pageCount_; ++i) {
        for (Edge* edge = vertices_[i].edges; edge != nullptr; edge = edge->next) {
            out[index].from = vertices_[i].url;
            out[index].to = vertices_[edge->to].url;
            ++index;
        }
    }
    return out;
}

void Graph::clear() {
    clearEdges();
    pageCount_ = 0;
    index_.clear();
}

}  // namespace browser
