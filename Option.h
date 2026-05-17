#ifndef OPTION_H
#define OPTION_H

#include <stdexcept>

template <class T>
class Option
{
    bool hasValue;
    T value;

public:
    Option() : hasValue(false) {}

    Option(const T& v) : hasValue(true), value(v) {}

    bool IsSome() const { 
        return hasValue;
    }

    bool IsNone() const { 
        return !hasValue;
    }

    T GetValue() const
    {
        if (!hasValue) throw std::runtime_error("Option is None");
        return value;
    }

    static Option<T> None() { 
        return Option<T>();
     }

    static Option<T> Some(const T& v) { 
        return Option<T>(v); 
    }
};

#endif