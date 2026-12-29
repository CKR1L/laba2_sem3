#include "Test.h"
#include "BinaryTree.h"
#include <source_location>
#include <sstream>
#include <stdexcept>
#include <string>

static void require(bool ok, const std::string& message,
                    const std::source_location& loc = std::source_location::current()) {
    if (!ok) {
        std::ostringstream os;
        os << "TEST FAILED at " << loc.file_name() << ':' << loc.line()
           << " - " << message;
        throw std::runtime_error(os.str());
    }
}

void runTests() {
    BinaryTree<int, std::string> t;
    t.insert(5, "five");
    t.insert(3, "three");
    t.insert(7, "seven");
    t.insert(1, "one");
    t.insert(4, "four");
    t.insert(6, "six");
    t.insert(8, "eight");

    require(t.size() == 7, "size");
    require(t.contains(5) && t.contains(1) && t.contains(8), "contains");
    require(!t.contains(2) && !t.contains(9), "not contains");
    require(t.roottree()->key == 5 && t.roottree()->value == "five", "root key and value");
    require(t.roottree()->left->key == 3 && t.roottree()->right->key == 7, "children keys");
    require(t.findByPath("0/0")->key == 1, "path");
    require(t.findByPath("0/0")->parent->key == 3, "parent");

    t.insert(3, "THREE");
    require(t.size() == 7 && t.get(3) == "THREE", "duplicate key updates value");
    t.get(3) = "three";
    require(t.find(3)->value == "three", "get returns mutable value");

    DynamicArray<int> sorted;
    t.traverse102([&](const int& key, const std::string&) { sorted.append(key); });
    DynamicArray<int> expected;
    for (int key : {1, 3, 4, 5, 6, 7, 8}) expected.append(key);
    require(sorted == expected, "in-order keys sorted");

    auto mapped = t.map([](const std::string& s) { return s.size(); });
    require(mapped.size() == 7 && mapped.get(5) == 4 && mapped.get(3) == 5, "map values");
    const int total = t.reduce([](int sum, const int&, const std::string& value) {
        return sum + static_cast<int>(value.size());
    }, 0);
    require(total == 29, "reduce values");

    for (const std::string format : {"K12", "1K2", "12K", "2K1"}) {
        auto saved = t.saveByFormat(format);
        BinaryTree<int, std::string> loaded;
        loaded.loadByFormat(saved, format);
        require(loaded == t && loaded.size() == t.size(), "save/load format " + format);
    }

    auto sub = t.extractSubtree(3);
    require(sub.size() == 3 && sub.contains(1) && sub.contains(4), "subtree");
    require(t.containsSubtree(sub), "contains subtree");

    require(t.remove(1) && !t.contains(1) && t.size() == 6, "remove leaf");
    require(t.remove(7) && !t.contains(7), "remove node with two children");
    require(t.contains(6) && t.contains(8) && t.size() == 5, "successor retained");
    require(!t.remove(999), "remove missing key");

    BinaryTree<std::string, int> hist;
    hist.insert("10-19", 0);
    hist.get("10-19")++;
    hist.insert("10-19", 5);
    require(hist.size() == 1 && hist.get("10-19") == 5, "histogram counter");

    BinaryTree<int, int> byPath;
    byPath.insert(5, 50);
    byPath.insert(3, 30);
    byPath.insert(7, 70);
    require(byPath.removeByPath("0") && byPath.size() == 2, "remove subtree by path");

    BinaryTree<std::string, std::string> text;
    text.insert("hello world", "some value");
    auto encoded = text.savePreorder();
    BinaryTree<std::string, std::string> decoded;
    decoded.loadPreorder(encoded);
    require(decoded == text, "quoted string roundtrip");
}
