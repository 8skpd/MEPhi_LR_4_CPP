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
    mutable MutableArraySequence<T>* cache;             //хранит уже вычисленные элементы
    mutable DynamicArray<bool>* computed;               //computed[i] == true означает, что cache[i] содержит реально вычисленное значение, а не заполнитель по умолчанию
    std::function<T(const Sequence<T>*)> generateRule;  //порождающее правило
    Cardinal length;                                    //хранит теоретическую длину последовательности
    bool isInfinite;                                    //Дублирует length.IsInfinite(), но оптимизирован для частых проверок

    void EnsureComputed(int index) const
    {
        if (index < 0) throw IndexOutOfRange();
        if (!length.IsInfinite() && index >= static_cast<int>(length.GetValue()))
            throw IndexOutOfRange();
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
    //Пустая конечная последовательность
    LazySequence() : cache(new MutableArraySequence<T>()), computed(new DynamicArray<bool>(0)), length(0), isInfinite(false) {}
    
    //Оборачивает уже существующий массив данных в интерфейс ленивой последовательности
    LazySequence(T* items, int count) : cache(new MutableArraySequence<T>(items, count)), computed(new DynamicArray<bool>(count)), length(count), isInfinite(false)
    {
        for (int i = 0; i < count; ++i) computed->Set(i, true);
    
    }
    //Создаёт последовательность, которая не хранит элементы, а хранит только правило их порождения
    LazySequence(std::function<T(const Sequence<T>*)> rule, Cardinal maxLen = Cardinal::Infinity())
        : cache(new MutableArraySequence<T>()), computed(new DynamicArray<bool>(0)), generateRule(rule), length(maxLen), isInfinite(maxLen.IsInfinite()) {}

    ~LazySequence()
    {
        delete cache;
        delete computed;
    }

    T Get(int index) const override { 
        EnsureComputed(index); 
        return cache->Get(index);
     }

    int GetLength() const override
    {
        if (isInfinite) throw std::runtime_error("Infinite length");
        return static_cast<int>(length.GetValue());
    }

    Cardinal GetCardinalLength() const override { 
        return length;
    }

    size_t GetMaterializedCount() const override
    {
        size_t c = 0;
        for (int i = 0; i < computed->GetSize(); ++i)
            if (computed->Get(i)) c++;
        return c;
    }

    T GetFirst() const override
    {
        if (length == Cardinal(0)) throw IndexOutOfRange();
        return Get(0);
    }

    T GetLast() const override
    {
        if (isInfinite || length == Cardinal(0)) throw IndexOutOfRange();
        return Get(static_cast<int>(length.GetValue()) - 1);
    }

    Sequence<T>* Append(T item) override
    {
        if (isInfinite) throw std::runtime_error("Cannot append to infinite");
        LazySequence<T>* res = new LazySequence<T>(*this);
        res->cache->Append(item);
        int s = res->computed->GetSize();
        DynamicArray<bool>* nc = new DynamicArray<bool>(s + 1);
        for (int i = 0; i < s; ++i) nc->Set(i, res->computed->Get(i));
        nc->Set(s, true);
        delete res->computed;
        res->computed = nc;
        res->length = length + Cardinal(1);
        return res;
    }

    Sequence<T>* Prepend(T item) override
    {
        LazySequence<T>* res = new LazySequence<T>();
        res->cache->Append(item);
        res->computed = new DynamicArray<bool>(1);
        res->computed->Set(0, true);
        res->generateRule = generateRule;
        res->length = length + Cardinal(1);
        res->isInfinite = isInfinite;
        return res;
    }

    Sequence<T>* InsertAt(T item, int index) override
    {
        if (index < 0) throw IndexOutOfRange();
        if (!isInfinite && index > static_cast<int>(length.GetValue())) throw IndexOutOfRange();

        LazySequence<T>* result = new LazySequence<T>();
        Sequence<T>* originalPtr = this;
        bool originalIsInfinite = isInfinite;

        result->isInfinite = originalIsInfinite;
        if (!originalIsInfinite)
        {
            result->length = length + Cardinal(1);
        }
        else
        {
            result->length = Cardinal::Infinity();
        }

        result->generateRule = [originalPtr, item, index](const Sequence<T>* seq) -> T
        {
            size_t matCount = seq->GetMaterializedCount();
            if (matCount == static_cast<size_t>(index)) return item;
            if (matCount < static_cast<size_t>(index)) return originalPtr->Get(matCount);
            return originalPtr->Get(matCount - 1);
        };

        return result;
    }

    Sequence<T>* Concat(Sequence<T>* other) override
    {
        LazySequence<T>* result = new LazySequence<T>();
        
        result->length = this->length + other->GetCardinalLength();
        result->isInfinite = result->length.IsInfinite();
        
        bool leftIsInfinite = this->isInfinite;
        size_t leftLen = leftIsInfinite ? 0 : this->length.GetValue();

        result->generateRule = [leftIsInfinite, leftLen, this, other](const Sequence<T>* seq) -> T
        {
            size_t matCount = seq->GetMaterializedCount();
            if (leftIsInfinite || matCount < leftLen)
            {
                return this->Get(static_cast<int>(matCount));
            }
            else
            {
                return other->Get(static_cast<int>(matCount - leftLen));
            }
        };

        return result;
    }

    Sequence<T>* GetSubsequence(int start, int end) override
    {
        if (start < 0 || (!isInfinite && start >= static_cast<int>(length.GetValue())) || end < start) throw IndexOutOfRange();
        LazySequence<T>* res = new LazySequence<T>();
        for (int i = start; i <= end; ++i)
        {
            res->cache->Append(Get(i));
            int s = res->computed->GetSize();
            DynamicArray<bool>* nc = new DynamicArray<bool>(s + 1);
            for (int j = 0; j < s; ++j) nc->Set(j, res->computed->Get(j));
            nc->Set(s, true);
            delete res->computed;
            res->computed = nc;
        }
        res->length = Cardinal(res->cache->GetLength());
        res->isInfinite = false;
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