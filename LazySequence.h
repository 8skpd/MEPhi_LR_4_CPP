#ifndef LAZY_SEQUENCE_H
#define LAZY_SEQUENCE_H

#include <functional>
#include "Sequence.h"
#include "ArraySequence.h"
#include "DynamicArray.h"
#include "Cardinal.h"
#include "Option.h"
#include "Generator.h"

template <class T>
class LazySequence : public Sequence<T>
{
    friend class Generator<T>;

private:
    mutable MutableArraySequence<T>* cache;
    mutable DynamicArray<bool>* computed;
    std::function<T(const LazySequence<T>*)> generateRule;
    Cardinal length;

    void EnsureComputed(int index) const
    {
        if (index < 0) throw IndexOutOfRange();
        if (!length.IsInfinite() && index >= static_cast<int>(length.GetValue())) throw IndexOutOfRange();
        while (cache->GetLength() <= index)
        {
            T val = generateRule(this);
            cache->Append(val);
            int s = computed->GetSize();
            DynamicArray<bool>* nc = new DynamicArray<bool>(s + 1);
            for (int i = 0; i < s; ++i) nc->Set(i, computed->Get(i));
            nc->Set(s, true);
            delete computed;
            computed = nc;
        }
    }

public:
    LazySequence() : cache(new MutableArraySequence<T>()), computed(new DynamicArray<bool>(0)), length(0) {}

    LazySequence(T* items, int count) : cache(new MutableArraySequence<T>(items, count)), computed(new DynamicArray<bool>(count)), length(count)
    {
        for (int i = 0; i < count; ++i) computed->Set(i, true);
    }

    LazySequence(std::function<T(const LazySequence<T>*)> rule, Cardinal maxLen = Cardinal::Infinity())
        : cache(new MutableArraySequence<T>()), computed(new DynamicArray<bool>(0)), generateRule(rule), length(maxLen) {}

    ~LazySequence() { delete cache; delete computed; }

    LazySequence(const LazySequence& other)
        : cache(new MutableArraySequence<T>(*other.cache)),
          computed(new DynamicArray<bool>(*other.computed)),
          generateRule(other.generateRule),
          length(other.length) {}

    LazySequence& operator=(const LazySequence& other) {
        if (this != &other) {
            delete cache;
            delete computed;
            cache = new MutableArraySequence<T>(*other.cache);
            computed = new DynamicArray<bool>(*other.computed);
            generateRule = other.generateRule;
            length = other.length;
        }
        return *this;
    }

    LazySequence(LazySequence&& other) noexcept
        : cache(other.cache), computed(other.computed),
          generateRule(std::move(other.generateRule)),
          length(other.length) {
        other.cache = new MutableArraySequence<T>();
        other.computed = new DynamicArray<bool>(0);
        other.length = Cardinal(0);
    }

    LazySequence& operator=(LazySequence&& other) noexcept {
        if (this != &other) {
            delete cache;
            delete computed;
            cache = other.cache;
            computed = other.computed;
            generateRule = std::move(other.generateRule);
            length = other.length;
            other.cache = new MutableArraySequence<T>();
            other.computed = new DynamicArray<bool>(0);
            other.length = Cardinal(0);
        }
        return *this;
    }

    T Get(int index) const override { EnsureComputed(index); return cache->Get(index); }

    int GetLength() const override
    {
        if (length.IsInfinite()) throw std::runtime_error("Infinite length");
        return static_cast<int>(length.GetValue());
    }

    T GetFirst() const override { if (length == Cardinal(0)) throw IndexOutOfRange(); return Get(0); }

    T GetLast() const override
    {
        if (length.IsInfinite() || length == Cardinal(0)) throw IndexOutOfRange();
        return Get(static_cast<int>(length.GetValue()) - 1);
    }

    Cardinal GetCardinalLength() const { 
        return length; 
    }

    size_t GetMaterializedCount() const
    {
        size_t c = 0;
        for (int i = 0; i < computed->GetSize(); ++i) if (computed->Get(i)) c++;
        return c;
    }

    Sequence<T>* Append(T item) override
    {
        if (length.IsInfinite()) throw std::runtime_error("Cannot append to infinite");
        LazySequence<T>* res = new LazySequence<T>(*this);
        res->cache->Append(item);
        int s = res->computed->GetSize();
        DynamicArray<bool>* nc = new DynamicArray<bool>(s + 1);
        for (int i = 0; i < s; ++i) nc->Set(i, res->computed->Get(i));
        nc->Set(s, true); delete res->computed; res->computed = nc;
        res->length = length + Cardinal(1);
        return res;
    }

    Sequence<T>* Prepend(T item) override
    {
        LazySequence<T>* res = new LazySequence<T>();
        res->cache->Append(item);
        res->computed = new DynamicArray<bool>(1); res->computed->Set(0, true);
        res->generateRule = generateRule; res->length = length + Cardinal(1);
        return res;
    }

    Sequence<T>* InsertAt(T item, int index) override
    {
        if (index < 0) throw IndexOutOfRange();
        if (!length.IsInfinite() && index > static_cast<int>(length.GetValue())) throw IndexOutOfRange();

        LazySequence<T>* result = new LazySequence<T>();
        Sequence<T>* originalPtr = this;
        bool originalIsInfinite = length.IsInfinite();
        size_t leftLen = originalIsInfinite ? 0 : length.GetValue();

        result->length = originalIsInfinite ? Cardinal::Infinity() : length + Cardinal(1);

        result->generateRule = [originalPtr, item, index, leftLen](const LazySequence<T>* seq) -> T
        {
            size_t matCount = seq->GetMaterializedCount();
            if (matCount == static_cast<size_t>(index)) return item;
            if (matCount < static_cast<size_t>(index)) return originalPtr->Get(static_cast<int>(matCount));
            return originalPtr->Get(static_cast<int>(matCount - 1));
        };
        return result;
    }

    Sequence<T>* Concat(Sequence<T>* other) override
    {
        LazySequence<T>* result = new LazySequence<T>();
        Sequence<T>* leftPtr = this;
        Sequence<T>* rightPtr = other;
        bool leftIsInfinite = length.IsInfinite();
        size_t leftLen = leftIsInfinite ? 0 : length.GetValue();

        bool rightIsInfinite = false;
        Cardinal rightLen(0);
        if (auto* rightLazy = dynamic_cast<LazySequence<T>*>(other))
        {
            rightIsInfinite = rightLazy->GetCardinalLength().IsInfinite();
            if (!rightIsInfinite) rightLen = rightLazy->GetCardinalLength();
        }
        else
        {
            try { 
                rightLen = Cardinal(other->GetLength()); 
            }
            catch (...) { 
                rightIsInfinite = true; 
            }
        }

        bool resultIsInfinite = leftIsInfinite || rightIsInfinite;
        result->length = resultIsInfinite ? Cardinal::Infinity() : length + rightLen;

        result->generateRule = [leftPtr, rightPtr, leftIsInfinite, leftLen](const LazySequence<T>* seq) -> T
        {
            size_t matCount = seq->GetMaterializedCount();
            if (leftIsInfinite || matCount < leftLen) return leftPtr->Get(static_cast<int>(matCount));
            return rightPtr->Get(static_cast<int>(matCount - leftLen));
        };
        return result;
    }

    Sequence<T>* GetSubsequence(int start, int end) override
    {
        if (start < 0 || (!length.IsInfinite() && start >= static_cast<int>(length.GetValue())) || end < start) throw IndexOutOfRange();
        LazySequence<T>* res = new LazySequence<T>();
        for (int i = start; i <= end; ++i)
        {
            res->cache->Append(Get(i));
            int s = res->computed->GetSize();
            DynamicArray<bool>* nc = new DynamicArray<bool>(s + 1);
            for (int j = 0; j < s; ++j) nc->Set(j, res->computed->Get(j));
            nc->Set(s, true); delete res->computed; res->computed = nc;
        }
        res->length = Cardinal(res->cache->GetLength());
        return res;
    }

    Option<T> TryGet(int index) const override
    {
        try { 
            return Option<T>::Some(Get(index)); 
        }
        catch (...) { 
            return Option<T>::None(); 
        }
    }

    Sequence<T>* Clone() const override { 
        return new LazySequence<T>(*this); 
    }
    Sequence<T>* CreateEmpty() const override { 
        return new LazySequence<T>(); 
    }

    
};

#endif