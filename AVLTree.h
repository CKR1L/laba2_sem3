#ifndef LR2_AVLTREE_H
#define LR2_AVLTREE_H

#include "UnqPtr.h"
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

template<typename K>
int avlDefaultComparator(const K& a, const K& b) {
    if (a < b) return -1;
    if (b < a) return 1;
    return 0;
}

template<typename K, typename V>
class AVLTree {
public:
    struct Node {
        K key;
        V value;
        int height = 1;
        UnqPtr<Node> left;
        UnqPtr<Node> right;
        Node(const K& k, const V& v) : key(k), value(v) {}
    };
    using Comparator = int (*)(const K&, const K&);

    AVLTree() : cmp_(&avlDefaultComparator<K>) {}
    explicit AVLTree(Comparator cmp) : cmp_(cmp) {
        if (!cmp_) throw std::invalid_argument("null comparator");
    }
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    AVLTree(AVLTree&&) noexcept = default;
    AVLTree& operator=(AVLTree&&) noexcept = default;

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    int height() const { return nodeHeight(root_.get()); }
    void clear() { root_.reset(); size_ = 0; }

    Node* insert(const K& key, const V& value) {
        bool added = false;
        insertRec(root_, key, value, added);
        if (added) ++size_;
        return find(key);
    }

    Node* find(const K& key) {
        Node* n = root_.get();
        while (n) {
            const int c = cmp_(key, n->key);
            if (!c) return n;
            n = (c < 0) ? n->left.get() : n->right.get();
        }
        return nullptr;
    }
    const Node* find(const K& key) const {
        const Node* n = root_.get();
        while (n) {
            const int c = cmp_(key, n->key);
            if (!c) return n;
            n = (c < 0) ? n->left.get() : n->right.get();
        }
        return nullptr;
    }
    bool contains(const K& key) const { return find(key) != nullptr; }
    V& get(const K& key) {
        Node* n = find(key);
        if (!n) throw std::out_of_range("ключ не найден");
        return n->value;
    }
    const V& get(const K& key) const {
        const Node* n = find(key);
        if (!n) throw std::out_of_range("ключ не найден");
        return n->value;
    }

    bool remove(const K& key) {
        const bool erased = removeRec(root_, key);
        if (erased) --size_;
        return erased;
    }

    template<typename F>
    void traverse102(F&& visit) const {
        inorder(root_.get(), visit);
    }

private:
    UnqPtr<Node> root_;
    std::size_t size_ = 0;
    Comparator cmp_;

    static int nodeHeight(const Node* p) { return p ? p->height : 0; }
    static void refresh(Node* p) {
        if (p) p->height = 1 + std::max(nodeHeight(p->left.get()), nodeHeight(p->right.get()));
    }
    static int balance(const Node* p) {
        return p ? nodeHeight(p->left.get()) - nodeHeight(p->right.get()) : 0;
    }
    static UnqPtr<Node> rotateLeft(UnqPtr<Node> parent) {
        auto pivot = std::move(parent->right);
        parent->right = std::move(pivot->left);
        pivot->left = std::move(parent);
        refresh(pivot->left.get());
        refresh(pivot.get());
        return pivot;
    }
    static UnqPtr<Node> rotateRight(UnqPtr<Node> parent) {
        auto pivot = std::move(parent->left);
        parent->left = std::move(pivot->right);
        pivot->right = std::move(parent);
        refresh(pivot->right.get());
        refresh(pivot.get());
        return pivot;
    }
    static void rebalance(UnqPtr<Node>& p) {
        if (!p) return;
        refresh(p.get());
        const int b = balance(p.get());
        if (b > 1) {
            if (balance(p->left.get()) < 0)
                p->left = rotateLeft(std::move(p->left));
            p = rotateRight(std::move(p));
        } else if (b < -1) {
            if (balance(p->right.get()) > 0)
                p->right = rotateRight(std::move(p->right));
            p = rotateLeft(std::move(p));
        }
    }
    void insertRec(UnqPtr<Node>& p, const K& key, const V& value, bool& added) {
        if (!p) {
            p = makeUnq<Node>(key, value);
            added = true;
            return;
        }
        int c = cmp_(key, p->key);
        if (c == 0) { p->value = value; return; }
        if (c < 0) insertRec(p->left, key, value, added);
        else insertRec(p->right, key, value, added);
        rebalance(p);
    }
    bool removeRec(UnqPtr<Node>& p, const K& key) {
        if (!p) return false;
        const int c = cmp_(key, p->key);
        bool removed = false;
        if (c < 0) removed = removeRec(p->left, key);
        else if (c > 0) removed = removeRec(p->right, key);
        else {
            removed = true;
            if (!p->left) { p = std::move(p->right); }
            else if (!p->right) { p = std::move(p->left); }
            else {
                Node* successor = p->right.get();
                while (successor->left) successor = successor->left.get();
                const K successorKey = successor->key;
                p->key = successor->key;
                p->value = successor->value;
                (void)removeRec(p->right, successorKey);
            }
        }
        if (removed) rebalance(p);
        return removed;
    }
    template<typename F>
    static void inorder(const Node* node, F& visit) {
        if (!node) return;
        inorder(node->left.get(), visit);
        visit(node->key, node->value);
        inorder(node->right.get(), visit);
    }
};

#endif // LR2_AVLTREE_H
