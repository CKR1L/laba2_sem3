#ifndef BINARYTREE_H
#define BINARYTREE_H
#ifndef LABA1_SEM3_BINARYTREE_H
#define LABA1_SEM3_BINARYTREE_H

#include "UnqPtr.h"
#include "DynamicArray.h"
#include <cctype>
#include <cstddef>
#include <functional>
#include <iomanip>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

template<typename T>
int treeDefaultComparator(const T& a, const T& b) {
    if (a < b) return -1;
    if (b < a) return 1;
    return 0;
}

template<typename K, typename V>
struct BinaryNode {
    K key;
    V value;
    BinaryNode* parent = nullptr;
    UnqPtr<BinaryNode> left;
    UnqPtr<BinaryNode> right;

    BinaryNode(const K& k, const V& v, BinaryNode* p = nullptr)
        : key(k), value(v), parent(p) {}

    UnqPtr<BinaryNode>& child(int i) { return i == 0 ? left : right; }
    const UnqPtr<BinaryNode>& child(int i) const { return i == 0 ? left : right; }
};

template<typename K, typename V>
class BinaryTree {
public:
    using Node = BinaryNode<K, V>;
    using Comparator = int (*)(const K&, const K&);

private:
    UnqPtr<Node> root;
    std::size_t size_ = 0;
    Comparator comparator_;

public:
    BinaryTree() : comparator_(&treeDefaultComparator<K>) {}
    explicit BinaryTree(Comparator cmp) : comparator_(cmp) {
        if (!cmp) throw std::invalid_argument("null comparator");
    }

    BinaryTree(BinaryTree&&) noexcept = default;
    BinaryTree& operator=(BinaryTree&&) noexcept = default;
    BinaryTree(const BinaryTree&) = delete;
    BinaryTree& operator=(const BinaryTree&) = delete;

    bool empty() const { return !root; }
    std::size_t size() const { return size_; }
    Node* roottree() { return root.get(); }
    const Node* roottree() const { return root.get(); }
    Comparator comparator() const { return comparator_; }

    void clear() { root.reset(); size_ = 0; }

    Node* insert(const K& key, const V& value) {
        UnqPtr<Node>* link = &root;
        Node* parent = nullptr;
        while (*link) {
            parent = link->get();
            const int c = comparator_(key, parent->key);
            if (c == 0) {
                parent->value = value;
                return parent;
            }
            link = c < 0 ? &parent->left : &parent->right;
        }
        *link = makeUnq<Node>(key, value, parent);
        ++size_;
        return link->get();
    }

    Node* insert_root(const K& key, const V& value) {
        if (root) throw std::logic_error("root already exists");
        return insert(key, value);
    }

    Node* find(const K& key) {
        Node* n = root.get();
        while (n) {
            const int c = comparator_(key, n->key);
            if (c == 0) return n;
            n = c < 0 ? n->left.get() : n->right.get();
        }
        return nullptr;
    }
    const Node* find(const K& key) const {
        const Node* n = root.get();
        while (n) {
            const int c = comparator_(key, n->key);
            if (c == 0) return n;
            n = c < 0 ? n->left.get() : n->right.get();
        }
        return nullptr;
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    V& get(const K& key) {
        Node* n = find(key);
        if (!n) throw std::out_of_range("key not found");
        return n->value;
    }
    const V& get(const K& key) const {
        const Node* n = find(key);
        if (!n) throw std::out_of_range("key not found");
        return n->value;
    }

    bool remove(const K& key) {
        UnqPtr<Node>* link = &root;
        while (*link) {
            const int c = comparator_(key, (*link)->key);
            if (c == 0) break;
            link = c < 0 ? &(*link)->left : &(*link)->right;
        }
        if (!*link) return false;
        removeNode(*link);
        return true;
    }

    bool removeByPath(const std::string& path) {
        Node* node = findByPath(path);
        if (node == root.get()) { clear(); return true; }
        Node* par = node->parent;
        for (int i = 0; i < 2; ++i) {
            if (par->child(i).get() == node) {
                size_ -= countNodes(node);
                par->child(i).reset();
                return true;
            }
        }
        return false;
    }

    Node* findByPath(const std::string& path) {
        if (!root) throw std::logic_error("empty tree");
        return findByRelativePath(root.get(), path);
    }
    const Node* findByPath(const std::string& path) const {
        return const_cast<BinaryTree*>(this)->findByPath(path);
    }
    Node* findByRelativePath(Node* start, const std::string& path) {
        if (!start) throw std::invalid_argument("null start");
        Node* cur = start;
        for (const std::string& token : splitPath(path)) {
            if (token == ".") continue;
            if (token == "..") {
                if (!cur->parent) throw std::out_of_range("above root");
                cur = cur->parent;
            } else {
                int idx = parseChildIndex(token);
                if (!cur->child(idx)) throw std::out_of_range("path not found");
                cur = cur->child(idx).get();
            }
        }
        return cur;
    }

    // Transform values, retaining keys (and their ordering).
    template<typename F>
    auto map(F f) const -> BinaryTree<K, std::decay_t<std::invoke_result_t<F, const V&>>> {
        using R = std::decay_t<std::invoke_result_t<F, const V&>>;
        BinaryTree<K, R> result(comparator_);
        traverseByFormat("K12", [&](const K& k, const V& v) { result.insert(k, f(v)); });
        return result;
    }

    template<typename U, typename F>
    U reduce(F f, U init) const {
        return reduceNode(root.get(), f, std::move(init));
    }

    BinaryTree extractSubtree(const K& key) const {
        const Node* node = find(key);
        if (!node) throw std::runtime_error("node not found");
        BinaryTree result(comparator_);
        result.root = cloneNode(node, nullptr);
        result.size_ = countNodes(node);
        return result;
    }
    bool containsSubtree(const BinaryTree& sub) const {
        return !sub.root || containsSubtreeNode(root.get(), sub.root.get());
    }

    void traverseByFormat(const std::string& format,
                          const std::function<void(const K&, const V&)>& visit) const {
        const DynamicArray<int> order = parseFormat(format);
        traverseRec(root.get(), order, visit);
    }
    void traverse12(const std::function<void(const K&, const V&)>& v) const { traverseByFormat("K12", v); }
    void traverse21(const std::function<void(const K&, const V&)>& v) const { traverseByFormat("12K", v); }
    void traverse102(const std::function<void(const K&, const V&)>& v) const { traverseByFormat("1K2", v); }

    std::string saveByFormat(const std::string& format) const {
        const DynamicArray<int> order = parseFormat(format);
        std::ostringstream os;
        serializeNode(root.get(), order, os);
        std::string s = os.str();
        if (!s.empty() && s.back() == ' ') s.pop_back();
        return s;
    }
    void loadByFormat(const std::string& text, const std::string& format) {
        const DynamicArray<int> order = parseFormat(format);
        if (trim(text).empty()) { clear(); return; }
        std::istringstream is(text);
        UnqPtr<Node> newRoot = parseNode(is, order, nullptr);
        std::string extra;
        if (is >> extra) throw std::runtime_error("extra tokens after tree");
        root = std::move(newRoot);
        size_ = countNodes(root.get());
    }
    std::string savePreorder() const { return saveByFormat("K12"); }
    void loadPreorder(const std::string& text) { loadByFormat(text, "K12"); }

    // Input format: "key value <- null" (root), then "key value <- parentKey".
    // Insertions follow BST rules; parentKey is retained for input compatibility.
    void loadParentPairs(const std::string& text) {
        BinaryTree tmp(comparator_);
        std::istringstream is(text);
        std::string line;
        while (std::getline(is, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto pos = line.find("<-");
            if (pos == std::string::npos) throw std::runtime_error("bad parent pair: " + line);
            std::istringstream entry(line.substr(0, pos));
            K key = readValue<K>(entry);
            V value = readValue<V>(entry);
            std::string tail;
            if (entry >> tail) throw std::runtime_error("extra fields in parent pair");
            const std::string parent = trim(line.substr(pos + 2));
            if (parent == "null") tmp.insert_root(key, value);
            else tmp.insert(key, value);
        }
        *this = std::move(tmp);
    }

    bool operator==(const BinaryTree& other) const {
        return isSameSubtree(root.get(), other.root.get());
    }
    bool operator!=(const BinaryTree& other) const { return !(*this == other); }

private:
    void removeNode(UnqPtr<Node>& target) {
        Node* raw = target.get();
        Node* par = raw->parent;
        if (!raw->left) {
            target = std::move(raw->right);
            if (target) target->parent = par;
        } else if (!raw->right) {
            target = std::move(raw->left);
            if (target) target->parent = par;
        } else {
            // Find successor by LINKS, not by value, so custom comparators work.
            UnqPtr<Node>* succLink = &raw->right;
            while ((*succLink)->left) succLink = &(*succLink)->left;
            Node* succ = succLink->get();
            raw->key = succ->key;
            raw->value = succ->value;
            Node* succParent = succ->parent;
            *succLink = std::move(succ->right);
            if (*succLink) (*succLink)->parent = succParent;
        }
        --size_;
    }

    static void traverseRec(const Node* n, const DynamicArray<int>& order,
                            const std::function<void(const K&, const V&)>& visit) {
        if (!n) return;
        for (int slot : order) {
            if (slot == -1) visit(n->key, n->value);
            else traverseRec(n->child(slot).get(), order, visit);
        }
    }
    template<typename U, typename F>
    static U reduceNode(const Node* n, F& f, U acc) {
        if (!n) return acc;
        acc = f(std::move(acc), n->key, n->value);
        acc = reduceNode(n->left.get(), f, std::move(acc));
        return reduceNode(n->right.get(), f, std::move(acc));
    }
    static std::size_t countNodes(const Node* n) {
        return n ? 1 + countNodes(n->left.get()) + countNodes(n->right.get()) : 0;
    }
    static UnqPtr<Node> cloneNode(const Node* n, Node* parent) {
        if (!n) return {};
        auto copy = makeUnq<Node>(n->key, n->value, parent);
        copy->left = cloneNode(n->left.get(), copy.get());
        copy->right = cloneNode(n->right.get(), copy.get());
        return copy;
    }
    static bool isSameSubtree(const Node* a, const Node* b) {
        if (!a || !b) return a == b;
        return a->key == b->key && a->value == b->value &&
               isSameSubtree(a->left.get(), b->left.get()) &&
               isSameSubtree(a->right.get(), b->right.get());
    }
    static bool containsSubtreeNode(const Node* n, const Node* sub) {
        return n && (isSameSubtree(n, sub) ||
                     containsSubtreeNode(n->left.get(), sub) ||
                     containsSubtreeNode(n->right.get(), sub));
    }

    template<typename T>
    static void writeValue(std::ostream& os, const T& v) {
        if constexpr (std::is_same_v<T, std::string>) os << std::quoted(v);
        else os << v;
    }
    template<typename T>
    static T readValue(std::istream& is) {
        T value{};
        if constexpr (std::is_same_v<T, std::string>) {
            if (!(is >> std::quoted(value))) throw std::runtime_error("cannot read string");
        } else if (!(is >> value)) throw std::runtime_error("cannot read value");
        return value;
    }
    static void serializeNode(const Node* n, const DynamicArray<int>& order, std::ostream& os) {
        if (!n) { os << "# "; return; }
        os << "N ";
        for (int slot : order) {
            if (slot == -1) {
                writeValue(os, n->key);
                os << ' ';
                writeValue(os, n->value);
                os << ' ';
            } else serializeNode(n->child(slot).get(), order, os);
        }
    }
    static UnqPtr<Node> parseNode(std::istream& is, const DynamicArray<int>& order, Node* parent) {
        std::string marker;
        if (!(is >> marker)) throw std::runtime_error("unexpected end of input");
        if (marker == "#") return {};
        if (marker != "N") throw std::runtime_error("expected N or #");
        // Node's key/value may not be default-constructible; read at key slot first.
        UnqPtr<Node> node;
        UnqPtr<Node> preLeft, preRight;
        for (int slot : order) {
            if (slot == -1) {
                K key = readValue<K>(is);
                V value = readValue<V>(is);
                node = makeUnq<Node>(key, value, parent);
                node->left = std::move(preLeft);
                node->right = std::move(preRight);
                if (node->left) node->left->parent = node.get();
                if (node->right) node->right->parent = node.get();
            } else {
                if (!node) {
                    // For non-preorder formats, consume a subtree before key/value.
                    // Preserve it temporarily until the owning node is created.
                    auto subtree = parseNode(is, order, nullptr);
                    // Format has only one visit slot, so stash pre-key subtree.
                    if (slot == 0) preLeft = std::move(subtree);
                    else preRight = std::move(subtree);
                } else {
                    node->child(slot) = parseNode(is, order, node.get());
                }
            }
        }
        return node;
    }

    static DynamicArray<int> parseFormat(const std::string& format) {
        DynamicArray<int> tokens;
        bool used[2] = {false, false};
        int kCount = 0;
        for (char ch : format) {
            if (ch == 'K' || ch == 'k') { tokens.append(-1); ++kCount; }
            else if (ch >= '1' && ch <= '2') {
                int idx = ch - '1';
                if (used[idx]) throw std::invalid_argument("duplicate child in format");
                used[idx] = true;
                tokens.append(idx);
            }
        }
        if (kCount != 1 || !used[0] || !used[1])
            throw std::invalid_argument("format must contain one K and both 1,2");
        return tokens;
    }
    static DynamicArray<std::string> splitPath(const std::string& path) {
        DynamicArray<std::string> result;
        if (path.empty() || path == "/") return result;
        std::size_t start = 0;
        while (start <= path.size()) {
            std::size_t pos = path.find('/', start);
            std::size_t end = pos == std::string::npos ? path.size() : pos;
            if (end > start) result.append(path.substr(start, end - start));
            if (pos == std::string::npos) break;
            start = pos + 1;
        }
        return result;
    }
    static int parseChildIndex(const std::string& token) {
        if (token.size() != 1 || token[0] < '0' || token[0] > '1')
            throw std::invalid_argument("child index must be 0 or 1: " + token);
        return token[0] - '0';
    }
    static std::string trim(const std::string& s) {
        std::size_t b = 0, e = s.size();
        while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
        while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
        return s.substr(b, e - b);
    }
};

template<typename K, typename V>
std::ostream& operator<<(std::ostream& os, const BinaryTree<K, V>& tree) {
    return os << tree.savePreorder();
}

#endif

#endif // BINARYTREE_H
