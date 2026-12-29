#ifndef LABA1_SEM3_DYNAMICARRAY_H
#define LABA1_SEM3_DYNAMICARRAY_H
#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include "Sequence.h"
#include "exception_array.h"
#include <memory>
#include <algorithm>

template<typename T>
class DynamicArray : public MutableSequence<T> {
    T* data;
    size_t sz;
    size_t cap;

    void checkIndex(size_t idx) const {
        if (idx >= sz) throw IndexOutOfBoundsException(idx, sz);
    }

    void grow(size_t newCap) {
        T* newData = new T[newCap];
        for (size_t i = 0; i < sz; ++i) newData[i] = std::move(data[i]);
        delete[] data;
        data = newData;
        cap  = newCap;
    }

public:
    DynamicArray() : data(nullptr), sz(0), cap(0) {}

    explicit DynamicArray(size_t n) : data(n ? new T[n] : nullptr), sz(n), cap(n) {}

    DynamicArray(size_t n, const T& fill) : data(n ? new T[n] : nullptr), sz(n), cap(n) {
        for (size_t i = 0; i < n; ++i) data[i] = fill;
    }

    DynamicArray(const DynamicArray& other) : sz(other.sz), cap(other.sz) {
        data = sz ? new T[sz] : nullptr;
        for (size_t i = 0; i < sz; ++i) data[i] = other.data[i];
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data(other.data), sz(other.sz), cap(other.cap) {
        other.data = nullptr;
        other.sz = 0;
        other.cap = 0;
    }

    ~DynamicArray() { delete[] data; }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            delete[] data;
            sz = other.sz;
            cap = other.sz;
            data = sz ? new T[sz] : nullptr;
            for (size_t i = 0; i < sz; ++i) data[i] = other.data[i];
        }
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) {
            delete[] data;
            data = other.data; sz = other.sz; cap = other.cap;
            other.data = nullptr; other.sz = 0; other.cap = 0;
        }
        return *this;
    }

    T&       operator[](size_t idx)       { return data[idx]; }
    const T& operator[](size_t idx) const { return data[idx]; }

    T*       begin()       { return data; }
    T*       end()         { return data + sz; }
    const T* begin() const { return data; }
    const T* end()   const { return data + sz; }


    bool operator==(const DynamicArray& other) const {
        if (sz != other.sz) return false;
        for (size_t i = 0; i < sz; ++i)
            if (!(data[i] == other.data[i])) return false;
        return true;
    }
    bool operator!=(const DynamicArray& other) const { return !(*this == other); }


    size_t getSize() const override { return sz; }
    bool isEmpty() const override { return sz == 0; }

    T get(size_t idx) const override {
        checkIndex(idx);
        return data[idx];
    }

    T getFirst() const override {
        if (isEmpty()) throw EmptySequenceException();
        return data[0];
    }

    T getLast() const override {
        if (isEmpty()) throw EmptySequenceException();
        return data[sz - 1];
    }

    int find(const T& val) const override {
        for (size_t i = 0; i < sz; ++i)
            if (data[i] == val) return static_cast<int>(i);
        return -1;
    }

    bool contains(const T& val) const override { return find(val) != -1; }

    std::unique_ptr<Sequence<T>> createEmpty() const override {
        return std::make_unique<DynamicArray<T>>();
    }

    std::unique_ptr<Sequence<T>> subseq(size_t start, size_t end) const override {
        if (start > end || end > sz) throw IndexOutOfBoundsException(end, sz);
        auto res = std::make_unique<DynamicArray<T>>();
        for (size_t i = start; i < end; ++i) res->append(data[i]);
        return res;
    }

    std::unique_ptr<Sequence<T>> concat(const Sequence<T>& other) const override {
        auto res = std::make_unique<DynamicArray<T>>();
        for (size_t i = 0; i < sz; ++i) res->append(data[i]);
        for (size_t i = 0; i < other.getSize(); ++i) res->append(other.get(i));
        return res;
    }

    std::unique_ptr<Sequence<T>> clone() const override {
        return std::make_unique<DynamicArray<T>>(*this);
    }

    void set(size_t idx, const T& val) override {
        checkIndex(idx);
        data[idx] = val;
    }

    void append(const T& val) override {
        if (sz == cap) grow(cap ? cap * 2 : 1);
        data[sz++] = val;
    }

    void prepend(const T& val) override { insertAt(0, val); }

    void insertAt(size_t idx, const T& val) override {
        if (idx > sz) throw IndexOutOfBoundsException(idx, sz);
        if (sz == cap) grow(cap ? cap * 2 : 1);
        for (size_t i = sz; i > idx; --i) data[i] = std::move(data[i - 1]);
        data[idx] = val;
        ++sz;
    }

    void removeAt(size_t idx) override {
        checkIndex(idx);
        for (size_t i = idx; i + 1 < sz; ++i) data[i] = std::move(data[i + 1]);
        --sz;
    }

    void clear() override { sz = 0; }

    void reserve(size_t n) { if (n > cap) grow(n); }
};

#endif // DYNAMIC_ARRAY_H
#endif //LABA1_SEM3_DYNAMICARRAY_H
