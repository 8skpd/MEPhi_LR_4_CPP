#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include "Exceptions.h"

template <class T>
class DynamicArray
{
    T* data;
    int size;

public:
    DynamicArray(int sz = 0) : size(sz)
    {
        data = (sz > 0) ? new T[sz] : nullptr;
    }

    DynamicArray(T* items, int count) : size(count)
    {
        data = new T[count];
        for (int i = 0; i < count; ++i) data[i] = items[i];
    }

    DynamicArray(const DynamicArray<T>& other) : size(other.size)
    {
        data = (size > 0) ? new T[size] : nullptr;
        for (int i = 0; i < size; ++i) data[i] = other.data[i];
    }

    ~DynamicArray() { delete[] data; }

    DynamicArray<T>& operator=(const DynamicArray<T>& other)
    {
        if (this != &other)
        {
            delete[] data;
            size = other.size;
            data = (size > 0) ? new T[size] : nullptr;
            for (int i = 0; i < size; ++i) data[i] = other.data[i];
        }
        return *this;
    }
    
    DynamicArray(DynamicArray&& other) noexcept : data(other.data), size(other.size) {
        other.data = nullptr;
        other.size = 0;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) {
            delete[] data;
            data = other.data;
            size = other.size;
            other.data = nullptr;
            other.size = 0;
        }
        return *this;
    }

    T Get(int index) const
    {
        if (index < 0 || index >= size) throw IndexOutOfRange();
        return data[index];
    }

    void Set(int index, T val)
    {
        if (index < 0 || index >= size) throw IndexOutOfRange();
        data[index] = val;
    }

    int GetSize() const { 
        return size; 
    }

    void Resize(int newSize, const T& fillVal = T())
    {
        T* newData = (newSize > 0) ? new T[newSize] : nullptr;
        int copyLen = (size < newSize) ? size : newSize;
        for (int i = 0; i < copyLen; ++i) newData[i] = data[i];
        for (int i = copyLen; i < newSize; ++i) newData[i] = fillVal;
        delete[] data;
        data = newData;
        size = newSize;
    }
};

#endif