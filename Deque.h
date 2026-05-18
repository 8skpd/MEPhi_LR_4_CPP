#ifndef DEQUE_H
#define DEQUE_H

#include "Sequence.h"
#include "ArraySequence.h"
#include <stdexcept>

template <class T>
class Deque {
private:
    Sequence<T>* data;

public:
    Deque() {
        data = new MutableArraySequence<T>();
    }

    Deque(T* items, int count) {
        data = new MutableArraySequence<T>(items, count);
    }

    Deque(Sequence<T>* seq) {
        data = seq ? seq->Clone() : new MutableArraySequence<T>();
    }

    Deque(const Deque& other) {
        data = other.data->Clone();
    }

    Deque& operator=(const Deque& other) {
        if (this != &other) {
            delete data;
            data = other.data->Clone();
        }
        return *this;
    }

    Deque(Deque&& other) noexcept : data(other.data) {
        other.data = new MutableArraySequence<T>();
    }

    Deque& operator=(Deque&& other) noexcept {
        if (this != &other) {
            delete data;
            data = other.data;
            other.data = new MutableArraySequence<T>();
        }
        return *this;
    }

    ~Deque() {
        delete data;
    }

    Deque<T>& PushFront(T item) {
        data = data->Prepend(item);
        return *this;
    }

    Deque<T>& PushBack(T item) {
        data = data->Append(item);
        return *this;
    }

    T PopFront()
    {
        if (data->GetLength() == 0) throw std::runtime_error("Deque is empty");
        T val = data->GetFirst();
        Sequence<T>* newSeq = (data->GetLength() == 1) ? data->CreateEmpty() 
                                                       : data->GetSubsequence(1, data->GetLength() - 1);
        delete data;
        data = newSeq;
        return val;
    }

    T PopBack()
    {
        if (data->GetLength() == 0) throw std::runtime_error("Deque is empty");
        T val = data->GetLast();
        Sequence<T>* newSeq = (data->GetLength() == 1) ? data->CreateEmpty() 
                                                       : data->GetSubsequence(0, data->GetLength() - 2);
        delete data;
        data = newSeq;
        return val;
    }

    T GetFront() const {
        if (data->GetLength() == 0) throw std::runtime_error("Deque is empty");
        return data->GetFirst();
    }

    T GetBack() const {
        if (data->GetLength() == 0) throw std::runtime_error("Deque is empty");
        return data->GetLast();
    }

    int GetLength() const {
        return data->GetLength();
    }

    bool IsEmpty() const {
        return data->GetLength() == 0;
    }

    T operator[](int index) const {
        return data->Get(index);
    }

    bool operator==(const Deque& other) const {
        if (data->GetLength() != other.data->GetLength()) return false;
        for (int i = 0; i < data->GetLength(); ++i) {
            if (data->Get(i) != other.data->Get(i)) return false;
        }
        return true;
    }

    Deque<T> operator+(const Deque<T>& other) const
    {
        Deque<T> result;
        delete result.data;
        Sequence<T>* temp = this->data->Clone();
        for (int i = 0; i < other.data->GetLength(); ++i)
        {
            Sequence<T>* next = temp->Append(other.data->Get(i));
            delete temp;
            temp = next;
        }
        result.data = temp;
        return result;
    }

    friend std::ostream& operator<<(std::ostream& os, const Deque& dq) {
        os << "[ ";
        for (int i = 0; i < dq.GetLength(); ++i) {
            os << dq.data->Get(i);
            if (i < dq.GetLength() - 1) os << ", ";
        }
        os << " ]";
        return os;
    }

    Deque<T>& Sort()
    {
        int len = data->GetLength();
        if (len <= 1) return *this;

        T* arr = new T[len];
        for (int i = 0; i < len; ++i) arr[i] = data->Get(i);

        // Пузырьковая сортировка
        for (int i = 0; i < len - 1; ++i)
            for (int j = 0; j < len - i - 1; ++j)
                if (arr[j] > arr[j + 1]) std::swap(arr[j], arr[j + 1]);

        Sequence<T>* temp = data->CreateEmpty();
        for (int i = 0; i < len; ++i)
        {
            Sequence<T>* next = temp->Append(arr[i]);
            delete temp;
            temp = next;
        }
        delete[] arr;
        delete data;
        data = temp;
        return *this;
    }

    Deque<T>& Merge(Deque<T>& other)
    {
        if (other.data->GetLength() == 0) return *this;
        if (data->GetLength() == 0)
        {
            delete data;
            data = other.data->Clone();
            return *this;
        }

        Sequence<T>* temp = data->CreateEmpty();
        int i = 0, j = 0;
        int len1 = data->GetLength(), len2 = other.data->GetLength();

        while (i < len1 && j < len2)
        {
            T val1 = data->Get(i), val2 = other.data->Get(j);
            Sequence<T>* next = temp->Append(val1 <= val2 ? val1 : val2);
            delete temp; temp = next;
            if (val1 <= val2) i++; else j++;
        }
        while (i < len1) { Sequence<T>* next = temp->Append(data->Get(i)); 
            delete temp; temp = next; i++; 
        }
        while (j < len2) { Sequence<T>* next = temp->Append(other.data->Get(j)); 
            delete temp; temp = next; j++; 
        }

        delete data;
        data = temp;
        return *this;
    }

    int CountInversions() const {
        int cnt = 0, len = data->GetLength();
        for (int i = 0; i < len; ++i)
            for (int j = i + 1; j < len; ++j)
                if (data->Get(i) > data->Get(j)) cnt++;
        return cnt;
    }

    bool ContainsSubsequence(const Deque& sub) const {
        int n = data->GetLength(), m = sub.data->GetLength();
        if (m > n) return false;
        for (int i = 0; i <= n - m; ++i) {
            bool ok = true;
            for (int j = 0; j < m; ++j) {
                if (data->Get(i + j) != sub.data->Get(j)) {
                    ok = false;
                    break;
                }
            }
            if (ok) return true;
        }
        return false;
    }

    static Deque<int> Range(int start, int end) {
        if (start > end) return Deque<int>();
        int cnt = end - start + 1;
        int* arr = new int[cnt];
        for (int i = 0; i < cnt; ++i) arr[i] = start + i;
        Deque res(arr, cnt);
        delete[] arr;
        return res;
    }
};

#endif