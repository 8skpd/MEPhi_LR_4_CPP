#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>

class IndexOutOfRange : public std::out_of_range
{
public:
    IndexOutOfRange() : std::out_of_range("Index out of range") {}
};

class EndOfStreamException : public std::runtime_error
{
public:
    EndOfStreamException() : std::runtime_error("End of stream reached") {}
};

class Exception {
public:
    virtual const char* what() const = 0;
    virtual ~Exception() {}
};

class EmptyStructureException : public Exception {
public:
    const char* what() const override {
        return "Structure is empty";
    }
};

#endif