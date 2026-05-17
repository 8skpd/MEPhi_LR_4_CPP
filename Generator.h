#ifndef GENERATOR_H
#define GENERATOR_H

#include <functional>
#include "Sequence.h"
#include "Cardinal.h"
#include "Option.h"

template <class T> class LazySequence;

template <class T>
class Generator
{
    const LazySequence<T>* owner;
    Cardinal maxLength;
    size_t currentIndex;

public:
    Generator(const LazySequence<T>* seq, Cardinal maxLen = Cardinal::Infinity())
        : owner(seq), maxLength(maxLen), currentIndex(0) {}

    bool HasNext() const
    {
        return maxLength.IsInfinite() || currentIndex < maxLength.GetValue();
    }

    T GetNext()
    {
        if (!HasNext()) throw std::runtime_error("Generator finished");
        size_t nextIdx = owner->GetMaterializedCount();
        T res = owner->Get(static_cast<int>(nextIdx));
        currentIndex++;
        return res;
    }

    Option<T> TryGetNext()
    {
        if (!HasNext()) return Option<T>::None();
        try { 
            return Option<T>::Some(GetNext()); 
        }
        catch (...) { 
            return Option<T>::None(); 
        }
    }

    size_t GetCurrentIndex() const { 
        return currentIndex; 
    }
    void Reset() { 
        currentIndex = 0; 
    }
};

#endif