#ifndef LABA1_SEM3_TREEEXCEPTIONS_H
#define LABA1_SEM3_TREEEXCEPTIONS_H

#include <stdexcept>
#include <string>

class TreeException : public std::runtime_error {
public:
    explicit TreeException(const std::string& msg) : std::runtime_error(msg) {}
};

class TreeEmptyException : public TreeException {
public:
    explicit TreeEmptyException(const std::string& msg = "дерево пустое")
        : TreeException(msg) {}
};

class NodeNotFoundException : public TreeException {
public:
    explicit NodeNotFoundException(const std::string& msg = "узел не найден")
        : TreeException(msg) {}
};

class InvalidPathException : public TreeException {
public:
    explicit InvalidPathException(const std::string& msg = "недопустимый путь")
        : TreeException(msg) {}
};

class InvalidFormatException : public TreeException {
public:
    explicit InvalidFormatException(const std::string& msg = "недопустимый формат")
        : TreeException(msg) {}
};

#endif //LABA1_SEM3_TREEEXCEPTIONS_H