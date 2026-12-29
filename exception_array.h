#ifndef LABA1_SEM3_EXCEPTION_ARRAY_H
#define LABA1_SEM3_EXCEPTION_ARRAY_H
#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

class SequenceException : public std::runtime_error {
public:
    explicit SequenceException(const std::string& msg) : std::runtime_error(msg) {}
};

class IndexOutOfBoundsException : public SequenceException {
public:
    IndexOutOfBoundsException(size_t index, size_t size)
        : SequenceException("Индекс " + std::to_string(index) +" за пределами допустимого. Размер: " + std::to_string(size)) {}
};

class EmptySequenceException : public SequenceException {
public:
    EmptySequenceException() : SequenceException("Пустая последовательность") {}
};

class InvalidBitValueException : public SequenceException {
public:
    explicit InvalidBitValueException(int value)
        : SequenceException("Недопустимое битовое значение " + std::to_string(value) +". Должно быть 0 или 1") {}
};

#endif
#endif //LABA1_SEM3_EXCEPTION_ARRAY_H
