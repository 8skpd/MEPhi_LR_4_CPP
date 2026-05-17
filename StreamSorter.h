#ifndef STREAM_SORTER_H
#define STREAM_SORTER_H

#include <functional>
#include <chrono>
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
private:
    size_t bufferSize;
    std::function<bool(const T&, const T&)> comparator;
    mutable SortStatistics stats; // mutable разрешает обновление статистики в const-контексте

    int binarySearchInsertPos(const DynamicArray<T>& buf, int currentLen, const T& item) const
    {
        int left = 0;
        int right = currentLen - 1;
        int pos = currentLen;

        while (left <= right)
        {
            stats.comparisons++;
            int mid = left + (right - left) / 2;
            if (comparator(item, buf.Get(mid)))
            {
                pos = mid;
                right = mid - 1;
            }
            else
            {
                left = mid + 1;
            }
        }
        return pos;
    }

    void insertElement(DynamicArray<T>& buf, int currentLen, const T& item) const
    {
        int pos = binarySearchInsertPos(buf, currentLen, item);
        for (int i = currentLen - 1; i >= pos; --i)
        {
            buf.Set(i + 1, buf.Get(i));
            stats.swaps++;
        }
        buf.Set(pos, item);
    }

public:
    StreamSorter(size_t bufSz = 1000000)
        : bufferSize(bufSz), comparator([](const T& a, const T& b) { return a < b; }) {}

    StreamSorter(std::function<bool(const T&, const T&)> comp, size_t bufSz = 1000000)
        : bufferSize(bufSz), comparator(comp) {}

    Sequence<T>* SortSequence(Sequence<T>* input)
    {
        stats = SortStatistics();
        auto start = std::chrono::high_resolution_clock::now();

        int len = input->GetLength();
        DynamicArray<T> buf(0);
        if (len > 0) buf.Resize(len);

        int currentSize = 0;
        for (int i = 0; i < len; ++i)
        {
            T val = input->Get(i);
            insertElement(buf, currentSize, val);
            currentSize++;
        }
        buf.Resize(currentSize);

        stats.totalElements = buf.GetSize();
        if (buf.GetSize() > static_cast<int>(bufferSize)) stats.isExternalSort = true;

        T* arr = new T[buf.GetSize()];
        for (size_t i = 0; i < buf.GetSize(); ++i) arr[i] = buf.Get(i);
        Sequence<T>* result = new MutableArraySequence<T>(arr, buf.GetSize());
        delete[] arr;

        auto end = std::chrono::high_resolution_clock::now();
        stats.timeMs = std::chrono::duration<double, std::milli>(end - start).count();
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