#ifndef LABA1_SEM3_SEQUENCE_H
#define LABA1_SEM3_SEQUENCE_H
#include <cstddef>
#include <memory>

template<typename T>
class Sequence {
public:
    virtual ~Sequence() = default;
    virtual size_t getSize() const = 0;
    virtual bool isEmpty() const = 0;
    virtual T get(size_t index) const = 0;
    virtual T getFirst() const = 0;
    virtual T getLast() const = 0;
    virtual int find(const T& value) const = 0;
    virtual bool contains(const T& value) const = 0;
    virtual std::unique_ptr<Sequence<T>> createEmpty() const = 0;
    virtual std::unique_ptr<Sequence<T>> subseq(size_t start, size_t end) const = 0;
    virtual std::unique_ptr<Sequence<T>> concat(const Sequence<T>& other) const = 0;
    virtual std::unique_ptr<Sequence<T>> clone() const = 0;
};

template<typename T>
class MutableSequence : public Sequence<T> {
public:
    virtual void set(size_t index, const T& value) = 0;
    virtual void append(const T& value) = 0;
    virtual void prepend(const T& value) = 0;
    virtual void insertAt(size_t index, const T& value) = 0;
    virtual void removeAt(size_t index) = 0;
    virtual void clear() = 0;
};

#endif