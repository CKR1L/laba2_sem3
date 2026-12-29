#include "AVLTree_test.h"
#include "AVLTree.h"
#include "AlphaPtr.h"
#include "Benchmark.h"
#include <cmath>
#include <stdexcept>
#include <string>

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
}
void runAVLTreeTests() {
    for (int variant = 0; variant < 4; ++variant) {
        AVLTree<int, int> tree;
        const int inputs[][3] = {{3, 2, 1}, {1, 2, 3}, {3, 1, 2}, {1, 3, 2}};
        for (int k : inputs[variant]) tree.insert(k, k * 10);
        check(tree.size() == 3 && tree.height() == 2, "AVL rotation height");
        int prev = 0;
        tree.traverse102([&](int k, int v) {
            check(k == prev + 1 && v == k * 10, "AVL inorder traversal");
            prev = k;
        });
        tree.insert(2, 99);
        check(tree.size() == 3 && tree.get(2) == 99, "AVL duplicate key updates");
        check(tree.remove(2) && !tree.contains(2) && tree.size() == 2, "AVL erase root");
    }
    AVLTree<int, int> tree;
    for (int i = 0; i < 2000; ++i) tree.insert(i, i);
    check(tree.height() <= 12, "AVL sorted inserts must stay balanced");
    for (int i = 0; i < 2000; i += 2) check(tree.remove(i), "AVL remove even keys");
    check(tree.size() == 1000 && tree.height() <= 12, "AVL removals stay balanced");
    for (int i = 0; i < 2000; ++i)
        check(tree.contains(i) == (i % 2 == 1), "AVL removed keys mismatch");
    check(!tree.remove(-1), "AVL remove missing key");

    AlphabeticalIndex balanced;
    BSTAlphabeticalIndex plain;
    const std::string text = "кот дом кот яблоко дом дерево кот";
    balanced.build(text, 20);
    plain.build(text, 20);
    check(balanced.toString() == plain.toString(), "BST/AVL alphabetical index differs");
    check(balanced.pageCount() == plain.pageCount(), "BST/AVL page numbering differs");
    check(balanced.pagesOf("кот") == plain.pagesOf("кот"), "BST/AVL pages differ");

    auto keys = lr2bench::makeKeys(200, 0);
    const auto generatedText = lr2bench::makeText(keys);
    balanced.build(generatedText, 100);
    plain.build(generatedText, 100);
    check(balanced.treeHeight() < plain.treeHeight(), "AVL should improve sorted-input tree height");
    check(balanced.toString() == plain.toString(), "AVL sorted index mismatch");

    auto hist = lr2bench::histogramBenchmark(100, 8, 1);
    check(hist.csv.find("histogram,ascending,BST") != std::string::npos, "histogram benchmark missing");
    auto idx = lr2bench::indexBenchmark(100, 1);
    check(idx.csv.find("index,ascending,AVL") != std::string::npos, "index benchmark missing");
    auto tr = lr2bench::treeBenchmark(100, 1);
    check(tr.csv.find("tree,ascending,AVL") != std::string::npos, "tree benchmark missing");
}
