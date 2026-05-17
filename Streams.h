#ifndef STREAMS_H
#define STREAMS_H

#include <fstream>
#include <sstream>
#include "Sequence.h"
#include "LazySequence.h"

template <class T>
class ReadOnlyStream
{
    Sequence<T>* source;
    size_t position;
    bool isOpen;
    bool canSeek;
    bool canGoBack;
    DynamicArray<T> cache;

public:
    ReadOnlyStream(Sequence<T>* seq) : source(seq), position(0), isOpen(false), canSeek(true), canGoBack(true), cache(0) {}

    ReadOnlyStream(LazySequence<T>* seq) : source(seq), position(0), isOpen(false), canSeek(true), canGoBack(true), cache(0) {}

    void Open() { 
        isOpen = true; 
    }

    void Close() { 
        isOpen = false; 
    }

    bool IsOpen() const { 
        return isOpen; 
    }

    bool IsEndOfStream() const
    {
        if (!isOpen || !source) return true;
        return position >= static_cast<size_t>(source->GetLength());
    }

    T Read()
    {
        if (!isOpen || IsEndOfStream()) throw EndOfStreamException();
        T val = source->Get(position);
        position++;
        if (canGoBack)
        {
            cache.Resize(cache.GetSize() + 1);
            cache.Set(cache.GetSize() - 1, val);
        }
        return val;
    }

    size_t GetPosition() const { 
        return position; 
    }

    bool IsCanSeek() const { 
        return canSeek; 
    }

    size_t Seek(size_t newIndex)
    {
        if (!canSeek || !isOpen) throw std::runtime_error("Seek not supported");
        position = newIndex;
        return position;
    }

    bool IsCanGoBack() const { 
        return canGoBack; 
    }

    T GoBack()
    {
        if (!canGoBack || position == 0) throw std::runtime_error("GoBack not supported");
        position--;
        return cache.Get(position);
    }

    ~ReadOnlyStream() {}
};

template <class T>
class WriteOnlyStream
{
    DynamicArray<T> buffer;
    size_t position;
    bool isOpen;
    std::string filename;
    bool toFile;

public:
    WriteOnlyStream() : position(0), isOpen(false), toFile(false) {}

    WriteOnlyStream(const std::string& fname) : position(0), isOpen(false), filename(fname), toFile(true) {}

    void Open() { 
        isOpen = true; 
    }

    void Close()
    {
        isOpen = false;
        if (toFile)
        {
            std::ofstream out(filename);
            for (int i = 0; i < buffer.GetSize(); ++i) out << buffer.Get(i) << "\n";
            out.close();
        }
    }

    size_t Write(T item)
    {
        if (!isOpen) throw std::runtime_error("Stream not open");
        buffer.Resize(buffer.GetSize() + 1);
        buffer.Set(buffer.GetSize() - 1, item);
        return ++position;
    }

    size_t GetPosition() const { 
        return position; 
    }

    const DynamicArray<T>& GetBuffer() const { 
        return buffer; 
    }

    ~WriteOnlyStream() { 
        if (isOpen) Close(); 
    }
};

#endif