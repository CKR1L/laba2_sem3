#include "AlphabeticalIndexTest.h"
#include "AlphaPtr.h"
#include <stdexcept>
#include <string>

namespace {
void check(bool condition, const std::string& test) {
    if (!condition) throw std::runtime_error("AlphabeticalIndex: " + test);
}

template<typename F>
void mustThrowInvalid(F callback, const std::string& test) {
    bool thrown = false;
    try { callback(); } catch (const std::invalid_argument&) { thrown = true; }
    check(thrown, test);
}
}

void runAlphabeticalIndexTests() {
    AlphabeticalIndex a;
    a.build("", 10);
    check(a.uniqueWords() == 0 && a.pageCount() == 0, "empty text");

    a.build("кот дом кот", 30);
    check(a.uniqueWords() == 2, "unique words");
    check(a.pagesOf("кот") == AlphabeticalIndex::Pages(1, 1), "same-page duplicate");
    check(a.toString() == "дом — 1\nкот — 1\n", "sorted output");

    a.build("aa bb cc dd", 8);
    check(a.pageCount() == 2, "two pages");
    check(a.wordsOnPage(1).getSize() == 1 && a.wordsOnPage(1)[0] == "aa", "first page half");
    check(a.wordsOnPage(2).getSize() == 3, "second page normal");
    check(a.pagesOf("dd")[0] == 2, "page assignment");

    a.build("aa aa aa aa", 4);
    check(a.pagesOf("aa").getSize() == 4, "one word on multiple pages");
    for (std::size_t n = 1; n <= 4; ++n)
        check(a.pagesOf("aa")[n-1] == n, "ascending pages");

    std::string repeated;
    for (int i = 0; i < 29; ++i) {
        if (i) repeated += ' ';
        repeated += "aa";
    }
    a.build(repeated, 8);
    check(a.pageCount() == 11, "10th page limit");
    check(a.wordsOnPage(10).getSize() == 2, "10th page at 3/4");

    a.build("кот дом", 8);
    check(a.pageCount() == 2, "utf8 counts characters, not bytes");
    check(a.pagesOf("дом")[0] == 2, "Cyrillic pages");

    a.build("abcdef", 8);
    check(a.pageCount() == 2 && a.wordsOnPage(1).isEmpty(), "empty first page allowed");
    check(a.pagesOf("abcdef")[0] == 2, "long first word on second page");
    mustThrowInvalid([&] { a.build("text", 1); }, "page size must be valid");
    mustThrowInvalid([&] { a.build("verylongword", 5); }, "word too long");
    check(a.contains("abcdef") && a.pageCount() == 2, "old data kept on failure");

    bool missing = false;
    try { (void)a.pagesOf("missing"); }
    catch (const std::out_of_range&) { missing = true; }
    check(missing, "missing word throws");

    a.build("   one   two  ", 20);
    check(a.uniqueWords() == 2 && !a.contains("abcdef"), "rebuild clears old data");
}
