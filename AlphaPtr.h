#ifndef ALPHAPTR_H
#define ALPHAPTR_H

#include "BinaryTree.h"
#include "AVLTree.h"
#include "DynamicArray.h"
#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

// Алфавитный указатель: слово -> DynamicArray<номеров страниц>.
// Нумерация страниц начинается с 1.
// Разделители — пробельные символы; пунктуация и регистр сохраняются.
template<template<typename, typename> class TreeTemplate>
class BasicAlphabeticalIndex {
public:
    using Page = std::size_t;
    using Pages = DynamicArray<Page>;
    using Words = DynamicArray<std::string>;
    using PageList = DynamicArray<Words>;

    void build(const std::string& text, std::size_t pageSize) {
        if (pageSize < 2)
            throw std::invalid_argument("Размер страницы должен быть не менее 2 символов");

        // Сначала создаём локальный результат: ошибка не изменит старый индекс.
        TreeTemplate<std::string, Pages> newIndex;
        PageList newPages;
        DynamicArray<std::size_t> newUsed;
        std::istringstream source(text);
        std::string word;

        while (source >> word) {
            const std::size_t length = utf8Length(word);
            if (length > pageSize)
                throw std::invalid_argument("Слово длиннее страницы: " + word);

            if (newPages.isEmpty()) {
                newPages.append(Words{});
                newUsed.append(0);
            }

            while (true) {
                const Page number = newPages.getSize();
                const std::size_t index = number - 1;
                const std::size_t limit = pageCapacity(number, pageSize);
                const std::size_t extraSpace = newPages[index].isEmpty() ? 0 : 1;
                const std::size_t required = length + extraSpace;

                if (required <= limit - newUsed[index]) {
                    newPages[index].append(word);
                    newUsed[index] += required;
                    break;
                }
                // Первая и каждая 10-я могут остаться пустыми, если слово
                // не помещается в их уменьшенную вместимость.
                newPages.append(Words{});
                newUsed.append(0);
            }

            const Page number = newPages.getSize();
            if (auto* node = newIndex.find(word)) {
                Pages& occurrences = node->value;
                if (occurrences.isEmpty() || occurrences.getLast() != number)
                    occurrences.append(number);
            } else {
                Pages occurrences;
                occurrences.append(number);
                newIndex.insert(word, occurrences);
            }
        }

        index_ = std::move(newIndex);
        pages_ = std::move(newPages);
        pageSize_ = pageSize;
    }

    bool contains(const std::string& word) const { return index_.contains(word); }
    const Pages& pagesOf(const std::string& word) const { return index_.get(word); }
    std::size_t uniqueWords() const { return index_.size(); }
    std::size_t pageCount() const { return pages_.getSize(); }
    std::size_t pageSize() const { return pageSize_; }
    int treeHeight() const { return treeHeightOf(index_); }

    const Words& wordsOnPage(Page number) const {
        if (number == 0 || number > pages_.getSize())
            throw std::out_of_range("Такой страницы нет");
        return pages_[number - 1];
    }

    std::string toString() const {
        std::ostringstream output;
        index_.traverse102([&](const std::string& word, const Pages& occurrences) {
            output << word << " — ";
            for (std::size_t i = 0; i < occurrences.getSize(); ++i) {
                if (i) output << ", ";
                output << occurrences[i];
            }
            output << '\n';
        });
        return output.str();
    }

private:
    TreeTemplate<std::string, Pages> index_;
    PageList pages_;
    std::size_t pageSize_ = 0;

    template<typename T>
    static auto treeHeightOf(const T& tree) -> decltype(tree.height()) {
        return tree.height();
    }
    static int treeHeightOf(const BinaryTree<std::string, Pages>& tree) {
        // BST высота вычисляется обходом существующей структуры.
        return bstHeight(tree.roottree());
    }
    static int bstHeight(const BinaryNode<std::string, Pages>* node) {
        if (!node) return 0;
        const int l = bstHeight(node->left.get());
        const int r = bstHeight(node->right.get());
        return 1 + (l > r ? l : r);
    }

    static std::size_t pageCapacity(Page number, std::size_t normal) {
        if (number == 1) return normal / 2;
        if (number % 10 == 0) return normal / 4 * 3 + (normal % 4) * 3 / 4;
        return normal;
    }


    static std::size_t utf8Length(const std::string& text) {
        std::size_t count = 0;
        for (std::size_t i = 0; i < text.size();) {
            const unsigned char lead = static_cast<unsigned char>(text[i]);
            std::size_t bytes = 0;
            if (lead < 0x80) bytes = 1;
            else if (lead >= 0xC2 && lead <= 0xDF) bytes = 2;
            else if (lead >= 0xE0 && lead <= 0xEF) bytes = 3;
            else if (lead >= 0xF0 && lead <= 0xF4) bytes = 4;
            else throw std::invalid_argument("Некорректная кодировка UTF-8");
            if (i + bytes > text.size())
                throw std::invalid_argument("Некорректная кодировка UTF-8");
            for (std::size_t j = 1; j < bytes; ++j) {
                if ((static_cast<unsigned char>(text[i + j]) & 0xC0) != 0x80)
                    throw std::invalid_argument("Некорректная кодировка UTF-8");
            }
            if (bytes == 3) {
                const unsigned char second = static_cast<unsigned char>(text[i + 1]);
                if ((lead == 0xE0 && second < 0xA0) ||
                    (lead == 0xED && second >= 0xA0))
                    throw std::invalid_argument("Некорректная кодировка UTF-8");
            }
            if (bytes == 4) {
                const unsigned char second = static_cast<unsigned char>(text[i + 1]);
                if ((lead == 0xF0 && second < 0x90) ||
                    (lead == 0xF4 && second >= 0x90))
                    throw std::invalid_argument("Некорректная кодировка UTF-8");
            }
            i += bytes;
            ++count;
        }
        return count;
    }
};

using AlphabeticalIndex = BasicAlphabeticalIndex<AVLTree>;
using BSTAlphabeticalIndex = BasicAlphabeticalIndex<BinaryTree>;

#endif // ALPHAPTR_H
