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
    std::function<T(const Sequence<T>*)> rule;
    Cardinal maxLength;
    size_t currentIndex;
    bool hasEnded;

public:
    Generator(const LazySequence<T>* seq, std::function<T(const Sequence<T>*)> r, Cardinal maxLen = Cardinal::Infinity())
        : owner(seq), rule(r), maxLength(maxLen), currentIndex(0), hasEnded(false) {}

    bool HasNext() const
    {
        if (hasEnded) return false;
        if (maxLength.IsInfinite()) return true;
        return currentIndex < maxLength.GetValue();
    }

    T GetNext()
    {
        if (!HasNext()) throw std::runtime_error("Generator finished");
        size_t nextIdx = owner->GetMaterializedCount();
        T res = owner->Get(nextIdx);
        currentIndex++;
        return res;
    }

    Option<T> TryGetNext()
    {
        try
        {
            if (!HasNext()) return Option<T>::None();
            return Option<T>::Some(GetNext());
        }
        catch (...)
        {
            hasEnded = true;
            return Option<T>::None();
        }
    }

    size_t GetCurrentIndex() const { 
        return currentIndex;
     }

    void Reset()
    {
        currentIndex = 0;
        hasEnded = false;
    }
};

#endif