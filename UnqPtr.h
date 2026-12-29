#ifndef LABA1_SEM3_UNQPTR_H
#define LABA1_SEM3_UNQPTR_H
#ifndef UnqPtr_h
#define UnqPtr_h
#include <type_traits>
#include <utility>

template<typename T> class UnqPtr;

template<typename T, typename... Args>
UnqPtr<T> makeUnq(Args&&... args);

template<typename T>
class UnqPtr {
    template<typename U> friend class UnqPtr;
    template<typename U, typename... Args>
    friend UnqPtr<U> makeUnq(Args&&... args);

    T* ptr = nullptr;

    explicit UnqPtr(T* p) : ptr(p) {}

public:
    UnqPtr() = default;

    UnqPtr(const UnqPtr&) = delete;
    UnqPtr& operator=(const UnqPtr&) = delete;

    UnqPtr(UnqPtr&& other) noexcept : ptr(other.ptr) {
        other.ptr = nullptr;
    }

    template<typename U, typename = std::enable_if_t<std::is_convertible<U*, T*>::value>>
    UnqPtr(UnqPtr<U>&& other) noexcept : ptr(other.release()) {}

    ~UnqPtr() { delete ptr; }

    UnqPtr& operator=(UnqPtr&& other) noexcept {
        if (this != &other) reset(other.release());
        return *this;
    }

    template<typename U, typename = std::enable_if_t<std::is_convertible<U*, T*>::value>>
    UnqPtr& operator=(UnqPtr<U>&& other) noexcept {
        reset(other.release());
        return *this;
    }

    T* get() const { return ptr; }

    T* release() {
        T* tmp = ptr;
        ptr = nullptr;
        return tmp;
    }

    void reset(T* p = nullptr) {
        delete ptr;
        ptr = p;
    }

    T& operator*() const { return *ptr; }
    T* operator->() const { return ptr; }
    operator bool() const { return ptr != nullptr; }
};

template<typename T, typename... Args>
UnqPtr<T> makeUnq(Args&&... args) {
    return UnqPtr<T>(new T(std::forward<Args>(args)...));
}

#endif

#endif //LABA1_SEM3_UNQPTR_H
