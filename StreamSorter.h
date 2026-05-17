#ifndef STREAM_SORTER_H
#define STREAM_SORTER_H

#include <functional>
#include "Sequence.h"
#include "ArraySequence.h"
#include "DynamicArray.h"

struct SortStatistics
{
    size_t totalElements = 0;
    size_t comparisons = 0;
    size_t swaps = 0;
    double timeMs = 0.0;
    bool isExternalSort = false;
};

template <class T>
class StreamSorter
{
    size_t bufferSize;
    std::function<bool(const T&, const T&)> comparator;
    SortStatistics stats;

    void heapifyDown(DynamicArray<T>& buf, size_t idx, size_t heapSize)
    {
        size_t largest = idx;
        size_t left = 2 * idx + 1;
        size_t right = 2 * idx + 2;

        if (left < heapSize && comparator(buf.Get(largest), buf.Get(left)))
            largest = left;
        if (right < heapSize && comparator(buf.Get(largest), buf.Get(right)))
            largest = right;

        if (largest != idx)
        {
            T tmp = buf.Get(idx);
            buf.Set(idx, buf.Get(largest));
            buf.Set(largest, tmp);
            stats.swaps++;
            heapifyDown(buf, largest, heapSize);
        }
    }

    void sortBuffer(DynamicArray<T>& buf)
    {
        size_t n = buf.GetSize();
        for (size_t i = n / 2; i > 0; --i) heapifyDown(buf, i - 1, n);
        for (size_t i = n; i > 1; --i)
        {
            T tmp = buf.Get(0);
            buf.Set(0, buf.Get(i - 1));
            buf.Set(i - 1, tmp);
            stats.swaps++;
            heapifyDown(buf, 0, i - 1);
        }
    }

public:
    StreamSorter(size_t bufSz = 1000000) : bufferSize(bufSz), comparator([](const T& a, const T& b) { return a < b; }) {}

    StreamSorter(std::function<bool(const T&, const T&)> comp, size_t bufSz = 1000000) : bufferSize(bufSz), comparator(comp) {}

    Sequence<T>* SortSequence(Sequence<T>* input)
    {
        stats = SortStatistics();
        DynamicArray<T> buf(input->GetLength());
        for (int i = 0; i < input->GetLength(); ++i) buf.Set(i, input->Get(i));
        stats.totalElements = buf.GetSize();
        if (buf.GetSize() > bufferSize) stats.isExternalSort = true;
        sortBuffer(buf);

        T* arr = new T[buf.GetSize()];
        for (size_t i = 0; i < buf.GetSize(); ++i) arr[i] = buf.Get(i);

        MutableArraySequence<T>* result = new MutableArraySequence<T>(arr, buf.GetSize());
        delete[] arr;
        return result;
    }

    SortStatistics GetStatistics() const { 
        return stats; 
    }

    void SetBufferSize(size_t sz) { 
        bufferSize = sz; 
    }

    void SetComparator(std::function<bool(const T&, const T&)> comp) { 
        comparator = comp; 
    }
};

#endif