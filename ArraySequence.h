#ifndef ARRAY_SEQUENCE_H
#define ARRAY_SEQUENCE_H

#include "Sequence.h"
#include "DynamicArray.h"

template <class T>
class MutableArraySequence : public Sequence<T>
{
    DynamicArray<T>* items;

public:
    MutableArraySequence() : items(new DynamicArray<T>(0)) {}

    MutableArraySequence(T* arr, int count) : items(new DynamicArray<T>(arr, count)) {}

    MutableArraySequence(const MutableArraySequence<T>& other) : items(new DynamicArray<T>(*other.items)) {}

    ~MutableArraySequence() { 
        delete items;
    }

    T Get(int index) const override { 
        return items->Get(index);
    }

    int GetLength() const override { 
        return items->GetSize();
    }

    T GetFirst() const override
    {
        if (items->GetSize() == 0) throw IndexOutOfRange();
        return items->Get(0);
    }

    T GetLast() const override
    {
        if (items->GetSize() == 0) throw IndexOutOfRange();
        return items->Get(items->GetSize() - 1);
    }

    Sequence<T>* Append(T item) override
    {
        items->Resize(items->GetSize() + 1);
        items->Set(items->GetSize() - 1, item);
        return this;
    }

    Sequence<T>* Prepend(T item) override
    {
        MutableArraySequence<T>* res = new MutableArraySequence<T>();
        res->Append(item);
        for (int i = 0; i < items->GetSize(); ++i) res->Append(items->Get(i));
        return res;
    }

    Sequence<T>* InsertAt(T item, int index) override
    {
        throw IndexOutOfRange();
    }

    Sequence<T>* Concat(Sequence<T>* list) override
    {
        MutableArraySequence<T>* res = new MutableArraySequence<T>();
        for (int i = 0; i < items->GetSize(); ++i) res->Append(items->Get(i));
        for (int i = 0; i < list->GetLength(); ++i) res->Append(list->Get(i));
        return res;
    }

    Sequence<T>* GetSubsequence(int start, int end) override
    {
        if (start < 0 || end >= items->GetSize() || end < start) throw IndexOutOfRange();
        Sequence<T>* res = this->CreateEmpty();
        for (int i = start; i <= end; ++i)
        {
            Sequence<T>* next = res->Append(items->Get(i));
            delete res;
            res = next;
        }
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
        return new MutableArraySequence<T>(*this); 
    }

    Sequence<T>* CreateEmpty() const override { 
        return new MutableArraySequence<T>(); 
    }

    MutableArraySequence(MutableArraySequence&& other) noexcept : items(other.items) {
        other.items = new DynamicArray<T>(0);
    }

    MutableArraySequence& operator=(MutableArraySequence&& other) noexcept {
        if (this != &other) {
            delete items;
            items = other.items;
            other.items = new DynamicArray<T>(0);
        }
        return *this;
    }
};

#endif