#ifndef CARDINAL_H
#define CARDINAL_H

#include <cstddef>
#include <stdexcept>

class Cardinal
{
    size_t value; //хранит конкретное численное значение длины, но только если последовательность конечна
    bool isInfinite;

public:
    Cardinal(size_t v = 0) : value(v), isInfinite(false) {}

    static Cardinal Infinity()
    {
        Cardinal c;
        c.isInfinite = true;
        return c;
    }

    bool IsInfinite() const { 
        return isInfinite;
     }

    size_t GetValue() const // получение размера
    {
        if (isInfinite) throw std::runtime_error("Cannot get value of infinite cardinal");
        return value;
    }

    bool operator<(const Cardinal& o) const
    {
        if (isInfinite) return false;
        if (o.isInfinite) return true;
        return value < o.value;
    }

    bool operator==(const Cardinal& o) const
    {
        if (isInfinite != o.isInfinite) return false;
        if (isInfinite) return true;
        return value == o.value;
    }

    bool operator!=(const Cardinal& o) const { 
        return !(*this == o); 
    }

    Cardinal operator+(const Cardinal& o) const
    {
        if (isInfinite || o.isInfinite) return Infinity();
        return Cardinal(value + o.value);
    }

    friend std::ostream& operator<<(std::ostream& os, const Cardinal& c)
    {
        if (c.isInfinite) os << "inf";
        else os << c.value;
        return os;
    }
};

#endif