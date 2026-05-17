#ifndef STREAMS_H
#define STREAMS_H

#include <fstream>
#include <sstream>
#include <string>
#include <functional>
#include "Sequence.h"
#include "LazySequence.h"
#include "Deque.h"

template <class T>
class ReadOnlyStream
{
private:
    Sequence<T>* source;
    std::ifstream fileStream;
    std::string filename;
    size_t position;
    bool isOpen;
    bool canSeek;
    bool canGoBack;
    Deque<T> cache;
    std::function<T(std::string)> deserializer;

    bool isFileMode() const { return !filename.empty(); }

public:
    ReadOnlyStream(Sequence<T>* seq, std::function<T(std::string)> deser = nullptr)
        : source(seq), position(0), isOpen(false), canSeek(true), canGoBack(true), deserializer(deser) {}

    ReadOnlyStream(const std::string& fname, std::function<T(std::string)> deser = nullptr)
        : source(nullptr), filename(fname), position(0), isOpen(false), canSeek(false), canGoBack(true), deserializer(deser) {}
    
    virtual void Open()
    {
        if (isOpen) return;
        if (isFileMode())
        {
            fileStream.open(filename);
            if (!fileStream.is_open())
                throw std::runtime_error("Cannot open file: " + filename);
        }
        isOpen = true;
    }

    virtual void Close()
    {
        if (!isOpen) return;
        if (isFileMode() && fileStream.is_open())
            fileStream.close();
        isOpen = false;
    }

    bool IsOpen() const { 
        return isOpen; 
    }

    virtual bool IsEndOfStream() const
    {
        if (!isOpen) return true;
        if (isFileMode()) return fileStream.eof();
        return source == nullptr || position >= static_cast<size_t>(source->GetLength());
    }

    virtual T Read()
    {
        if (!isOpen) throw std::runtime_error("Stream not open");
        if (IsEndOfStream()) throw std::runtime_error("End of stream");

        T val;
        if (isFileMode())
        {
            std::string token;
            fileStream >> token;
            if (fileStream.fail()) throw std::runtime_error("Read error or invalid data format");
            if (deserializer) val = deserializer(token);
            else
            {
                std::istringstream iss(token);
                iss >> val;
                if (iss.fail()) throw std::runtime_error("Deserialization failed");
            }
        }
        else
        {
            val = source->Get(position);
        }
        position++;
        if (canGoBack) cache.PushBack(val);
        return val;
    }

    virtual size_t GetPosition() const { 
        return position; 
    }
    bool IsCanSeek() const { 
        return canSeek; 
    }

    virtual size_t Seek(size_t newIndex)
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
        return cache[static_cast<int>(position)];
    }

    ~ReadOnlyStream() { 
        if (isOpen) Close(); 
    }
};

template <class T>
class WriteOnlyStream
{
private:
    Deque<T> buffer;
    size_t position;
    bool isOpen;
    std::string filename;
    bool toFile;
    std::function<std::string(T)> serializer;

public:
    WriteOnlyStream(std::function<std::string(T)> ser = nullptr)
        : position(0), isOpen(false), filename(""), toFile(false), serializer(ser) {}

    WriteOnlyStream(const std::string& fname, std::function<std::string(T)> ser = nullptr)
        : position(0), isOpen(false), filename(fname), toFile(true), serializer(ser) {}

    virtual void Open() { 
        isOpen = true; 
    }

    virtual void Close()
    {
        if (!isOpen) return;
        if (toFile && !filename.empty())
        {
            std::ofstream out(filename);
            if (out.is_open())
            {
                for (int i = 0; i < buffer.GetLength(); ++i)
                {
                    std::string repr;
                    if (serializer) repr = serializer(buffer[i]);
                    else
                    {
                        std::ostringstream oss;
                        oss << buffer[i];
                        repr = oss.str();
                    }
                    out << repr;
                    if (i < buffer.GetLength() - 1) out << "\n";
                }
                out.close();
            }
            else
            {
                throw std::runtime_error("Cannot open file for writing: " + filename);
            }
        }
        isOpen = false;
    }

    virtual size_t Write(T item)
    {
        if (!isOpen) throw std::runtime_error("Stream not open");
        buffer.PushBack(item);
        return ++position;
    }

    virtual size_t GetPosition() const { 
        return position; 
    }
    const Deque<T>& GetBuffer() const { 
        return buffer; 
    }

    ~WriteOnlyStream() { 
        if (isOpen) Close(); 
    }
};

#endif