#pragma once

#include <string>

namespace browser {

// Self balancing binary search tree keyed by visit time.
class AVLTree {
public:
    struct Visit {
        long long time;
        std::string url;
    };

    AVLTree();
    ~AVLTree();

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    bool insert(long long time, const std::string& url);
    bool remove(long long time, std::string& removedUrl);
    const Visit* find(long long time) const;
    long long firstAtOrAfter(long long time) const;
    int fillSorted(Visit* out, int capacity) const;

    int size() const { return count_; }
    int height() const { return nodeHeight(root_); }
    void clear();

private:
    struct Node {
        Visit visit;
        int height;
        Node* left;
        Node* right;
    };

    static int nodeHeight(const Node* node) { return node == nullptr ? 0 : node->height; }
    static int balanceFactor(const Node* node) {
        return node == nullptr ? 0 : nodeHeight(node->left) - nodeHeight(node->right);
    }
    static void updateHeight(Node* node);
    static Node* rotateLeft(Node* node);
    static Node* rotateRight(Node* node);
    static Node* rebalance(Node* node);
    static Node* insertNode(Node* node, long long time, const std::string& url, bool& inserted);
    static Node* removeNode(Node* node, long long time, std::string& removedUrl, bool& removed);
    static Node* minNode(Node* node);
    static void destroy(Node* node);
    static void fill(Node* node, Visit* out, int capacity, int& next);

    Node* root_;
    int count_;
};

}  // namespace browser
