#ifndef SORTED_STREAMS_H
#define SORTED_STREAMS_H

#include <algorithm>
#include <fstream>
#include "Streams.h"
#include "Deque.h"

template <class T>
class SortedReadOnlyStream : public ReadOnlyStream<T> {
private:
    Deque<T> sortedData;
    size_t currentPos;
    bool isLoaded;

    // Убран const, так как метод вызывает Read() и изменяет состояние
    void loadAndSort() {
        if (isLoaded) return;
        while (!ReadOnlyStream<T>::IsEndOfStream()) {
            try { sortedData.PushBack(ReadOnlyStream<T>::Read()); }
            catch (...) { break; }
        }
        int len = sortedData.GetLength();
        if (len > 1) {
            T* arr = new T[len];
            for(int i=0; i<len; ++i) arr[i] = sortedData[i];
            std::sort(arr, arr + len);
            sortedData = Deque<T>(arr, len);
            delete[] arr;
        }
        isLoaded = true;
        currentPos = 0;
    }

public:
    SortedReadOnlyStream(Sequence<T>* seq)
        : ReadOnlyStream<T>(seq), currentPos(0), isLoaded(false) {}
    SortedReadOnlyStream(const std::string& fname)
        : ReadOnlyStream<T>(fname), currentPos(0), isLoaded(false) {}

    void Open() override {
        ReadOnlyStream<T>::Open();
        loadAndSort();
    }

    T Read() override {
        loadAndSort();
        if (currentPos >= static_cast<size_t>(sortedData.GetLength()))
            throw std::runtime_error("End of sorted stream");
        T val = sortedData[static_cast<int>(currentPos)];
        currentPos++;
        return val;
    }

    // const метод больше не вызывает loadAndSort()
    bool IsEndOfStream() const override {
        if (!isLoaded) return ReadOnlyStream<T>::IsEndOfStream();
        return currentPos >= static_cast<size_t>(sortedData.GetLength());
    }

    // const метод просто возвращает состояние
    size_t GetPosition() const override {
        if (!isLoaded) return ReadOnlyStream<T>::GetPosition();
        return currentPos;
    }

    size_t Seek(size_t idx) override {
        loadAndSort();
        if (idx >= static_cast<size_t>(sortedData.GetLength()))
            throw std::runtime_error("Seek out of bounds");
        currentPos = idx;
        return currentPos;
    }
};

template <class T>
class SortedWriteOnlyStream : public WriteOnlyStream<T> {
private:
    Deque<T> sortedBuffer;
    std::string filename;
    bool toFile;
    bool isOpen;

public:
    SortedWriteOnlyStream() : isOpen(false), toFile(false) {}
    SortedWriteOnlyStream(const std::string& fname) : isOpen(false), filename(fname), toFile(true) {}

    void Open() override { isOpen = true; }

    void Close() override {
        if (!isOpen) return;
        if (toFile && !filename.empty()) {
            std::ofstream out(filename);
            for (int i = 0; i < sortedBuffer.GetLength(); ++i)
                out << sortedBuffer[i] << "\n";
            out.close();
        }
        isOpen = false;
    }

    size_t Write(T item) override {
        if (!isOpen) throw std::runtime_error("Stream not open");
        
        int len = sortedBuffer.GetLength();
        int left = 0, right = len - 1, pos = len;
        while (left <= right) {
            int mid = left + (right - left) / 2;
            if (item < sortedBuffer[mid]) {
                pos = mid;
                right = mid - 1;
            } else {
                left = mid + 1;
            }
        }

        Deque<T> newBuffer;
        for(int i=0; i<pos; ++i) newBuffer.PushBack(sortedBuffer[i]);
        newBuffer.PushBack(item);
        for(int i=pos; i<len; ++i) newBuffer.PushBack(sortedBuffer[i]);
        
        sortedBuffer = std::move(newBuffer);
        return sortedBuffer.GetLength();
    }

    size_t GetPosition() const override { return sortedBuffer.GetLength(); }
    const Deque<T>& GetSortedBuffer() const { return sortedBuffer; }

    ~SortedWriteOnlyStream() { if (isOpen) Close(); }
};

#endif