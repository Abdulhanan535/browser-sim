#include "AVLTree.hpp"

namespace browser {

AVLTree::AVLTree() : root_(nullptr), count_(0) {}

AVLTree::~AVLTree() {
    clear();
}

void AVLTree::updateHeight(Node* node) {
    int left = nodeHeight(node->left);
    int right = nodeHeight(node->right);
    node->height = 1 + (left > right ? left : right);
}

AVLTree::Node* AVLTree::rotateRight(Node* node) {
    Node* newRoot = node->left;
    node->left = newRoot->right;
    newRoot->right = node;
    updateHeight(node);
    updateHeight(newRoot);
    return newRoot;
}

AVLTree::Node* AVLTree::rotateLeft(Node* node) {
    Node* newRoot = node->right;
    node->right = newRoot->left;
    newRoot->left = node;
    updateHeight(node);
    updateHeight(newRoot);
    return newRoot;
}

AVLTree::Node* AVLTree::rebalance(Node* node) {
    if (node == nullptr) return nullptr;

    updateHeight(node);
    int balance = balanceFactor(node);

    if (balance > 1) {
        if (balanceFactor(node->left) < 0) node->left = rotateLeft(node->left);
        return rotateRight(node);
    }
    if (balance < -1) {
        if (balanceFactor(node->right) > 0) node->right = rotateRight(node->right);
        return rotateLeft(node);
    }
    return node;
}

AVLTree::Node* AVLTree::insertNode(Node* node, long long time,
                                  const std::string& url, bool& inserted) {
    if (node == nullptr) {
        inserted = true;
        return new Node{{time, url}, 1, nullptr, nullptr};
    }
    if (time == node->visit.time) {
        inserted = false;
        return node;
    }
    if (time < node->visit.time) {
        node->left = insertNode(node->left, time, url, inserted);
    } else {
        node->right = insertNode(node->right, time, url, inserted);
    }
    return rebalance(node);
}

AVLTree::Node* AVLTree::minNode(Node* node) {
    while (node->left != nullptr) node = node->left;
    return node;
}

AVLTree::Node* AVLTree::removeNode(Node* node, long long time,
                                  std::string& removedUrl, bool& removed) {
    if (node == nullptr) {
        removed = false;
        return nullptr;
    }

    if (time < node->visit.time) {
        node->left = removeNode(node->left, time, removedUrl, removed);
    } else if (time > node->visit.time) {
        node->right = removeNode(node->right, time, removedUrl, removed);
    } else {
        removed = true;
        removedUrl = node->visit.url;
        if (node->left == nullptr || node->right == nullptr) {
            Node* child = node->left != nullptr ? node->left : node->right;
            delete node;
            return child;
        }
        Node* successor = minNode(node->right);
        node->visit = successor->visit;
        std::string ignoredUrl;
        bool ignoredFlag = false;
        node->right = removeNode(node->right, successor->visit.time, ignoredUrl, ignoredFlag);
    }
    if (!removed) return node;
    return rebalance(node);
}

void AVLTree::destroy(Node* node) {
    if (node == nullptr) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void AVLTree::fill(Node* node, Visit* out, int capacity, int& next) {
    if (node == nullptr || next >= capacity) return;
    fill(node->left, out, capacity, next);
    if (next < capacity) out[next++] = node->visit;
    fill(node->right, out, capacity, next);
}

bool AVLTree::insert(long long time, const std::string& url) {
    bool inserted = false;
    root_ = insertNode(root_, time, url, inserted);
    if (inserted) ++count_;
    return inserted;
}

bool AVLTree::remove(long long time, std::string& removedUrl) {
    bool removed = false;
    root_ = removeNode(root_, time, removedUrl, removed);
    if (removed) --count_;
    return removed;
}

const AVLTree::Visit* AVLTree::find(long long time) const {
    Node* node = root_;
    while (node != nullptr) {
        if (time == node->visit.time) return &node->visit;
        node = time < node->visit.time ? node->left : node->right;
    }
    return nullptr;
}

long long AVLTree::firstAtOrAfter(long long time) const {
    long long result = -1;
    Node* node = root_;
    while (node != nullptr) {
        if (node->visit.time >= time) {
            result = node->visit.time;
            node = node->left;
        } else {
            node = node->right;
        }
    }
    return result;
}

int AVLTree::fillSorted(Visit* out, int capacity) const {
    int next = 0;
    fill(root_, out, capacity, next);
    return next;
}

void AVLTree::clear() {
    destroy(root_);
    root_ = nullptr;
    count_ = 0;
}

}  // namespace browser
