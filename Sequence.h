#ifndef SEQUENCE_H
#define SEQUENCE_H

#include "Exceptions.h"
#include "Option.h"
#include "Cardinal.h"

template <class T>
class Sequence
{
public:
    virtual T Get(int index) const = 0;
    virtual int GetLength() const = 0;
    virtual Cardinal GetCardinalLength() const { return Cardinal(GetLength()); }
    virtual size_t GetMaterializedCount() const { return GetLength(); }
    virtual T GetFirst() const = 0;
    virtual T GetLast() const = 0;
    virtual Sequence<T>* Append(T item) = 0;
    virtual Sequence<T>* Prepend(T item) = 0;
    virtual Sequence<T>* InsertAt(T item, int index) = 0;
    virtual Sequence<T>* Concat(Sequence<T>* list) = 0;
    virtual Sequence<T>* GetSubsequence(int start, int end) = 0;
    virtual Option<T> TryGet(int index) const = 0;
    virtual Sequence<T>* Clone() const = 0;
    virtual Sequence<T>* CreateEmpty() const = 0;
    virtual ~Sequence() {}
};

#endif