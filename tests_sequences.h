#ifndef TESTS_CORE_H
#define TESTS_CORE_H

#include <iostream>
#include <string>
#include "Cardinal.h"
#include "Option.h"
#include "LazySequence.h"
#include "Generator.h"

extern int passed;
extern int failed;
void test(bool cond, const std::string& desc);
void section(const std::string& t);

inline void testCardinal()
{
    section("Cardinal");
    test(Cardinal(5).GetValue() == 5, "Cardinal: Finite value");
    test(Cardinal::Infinity().IsInfinite(), "Cardinal: Infinite flag");
    test(Cardinal(10) < Cardinal::Infinity(), "Cardinal: Comparison with infinity");
    test(Cardinal(10) + Cardinal::Infinity() == Cardinal::Infinity(), "Cardinal: Transfinite addition");
}

inline void testLazySequence()
{
    section("LazySequence");
    auto fibRule = [](const LazySequence<int>* s) -> int
    {
        size_t cnt = s->GetMaterializedCount();
        if (cnt == 0) return 1;
        if (cnt == 1) return 1;
        return s->Get(static_cast<int>(cnt) - 1) + s->Get(static_cast<int>(cnt) - 2);
    };
    LazySequence<int>* fib = new LazySequence<int>(fibRule, Cardinal::Infinity());
    test(fib->GetCardinalLength().IsInfinite(), "Fib infinite");
    test(fib->Get(0) == 1 && fib->Get(1) == 1 && fib->Get(9) == 55, "Fib values correct");
    test(fib->GetMaterializedCount() == 10, "Memoization count");

    test(fib->GetFirst() == 1, "LazySeq: GetFirst correct");

    int arr[] = {1, 2, 3};
    LazySequence<int>* finiteSeq = new LazySequence<int>(arr, 3);
    test(finiteSeq->GetLast() == 3, "LazySeq: GetLast correct on finite sequence");
    
    delete finiteSeq;
    delete fib;
}

inline void testGenerator()
{
    section("Generator Tests");
    auto rule = [](const LazySequence<int>* s) -> int
    {
        size_t c = s->GetMaterializedCount();
        return (c == 0) ? 10 : s->Get(static_cast<int>(c) - 1) + 5;
    };
    LazySequence<int>* seq = new LazySequence<int>(rule, Cardinal(3));
    Generator<int> gen(seq, Cardinal(3));

    test(gen.HasNext(), "Gen: HasNext true initially");
    test(gen.GetCurrentIndex() == 0, "Gen: Index starts at 0");
    
    Option<int> val1 = gen.TryGetNext();
    test(val1.IsSome() && val1.GetValue() == 10, "Gen: TryGetNext returns correct value");
    
    test(gen.GetNext() == 15, "Gen: GetNext returns second value");
    test(gen.GetNext() == 20, "Gen: GetNext returns third value");
    test(gen.HasNext() == false, "Gen: Exhausted after limit");
    test(gen.TryGetNext().IsNone(), "Gen: Returns None when empty");
    
    gen.Reset();
    test(gen.GetCurrentIndex() == 0 && gen.HasNext(), "Gen: Reset restores state");
    delete seq;
}

inline void testLazyOperations()
{
    section("LazySequence Operations: InsertAt, Concat, GetSubsequence");
    
    // InsertAt Test
    {
        auto rule = [](const LazySequence<int>* s) -> int
        {
            size_t c = s->GetMaterializedCount();
            return static_cast<int>(c * 10 + 10);
        };
        LazySequence<int>* base = new LazySequence<int>(rule, Cardinal(3));
        test(base->GetMaterializedCount() == 0, "InsertAt: Base starts empty");
        
        LazySequence<int>* inserted = static_cast<LazySequence<int>*>(base->InsertAt(15, 1));
        test(inserted->GetMaterializedCount() == 0, "InsertAt: Result starts empty (lazy)");
        test(inserted->GetLength() == 4, "InsertAt: Length increased correctly");
        test(inserted->Get(0) == 10 && inserted->Get(1) == 15 && inserted->Get(3) == 30, "InsertAt: Elements shifted correctly");
        
        inserted->Get(2);
        test(inserted->GetMaterializedCount() >= 3, "InsertAt: Materializes on demand");

        delete inserted;
        delete base;
    }

    // Concat Test
    {
        auto rule1 = [](const LazySequence<int>* s) -> int { return static_cast<int>(s->GetMaterializedCount() * 10 + 10); };
        auto rule2 = [](const LazySequence<int>* s) -> int { return static_cast<int>(s->GetMaterializedCount() * 100 + 100); };
        LazySequence<int>* s1 = new LazySequence<int>(rule1, Cardinal(2));
        LazySequence<int>* s2 = new LazySequence<int>(rule2, Cardinal(3));
        
        LazySequence<int>* conc = static_cast<LazySequence<int>*>(s1->Concat(s2));
        test(conc->GetMaterializedCount() == 0, "Concat: No materialization at creation");
        test(conc->GetLength() == 5, "Concat: Total length matches");
        test(conc->Get(0) == 10 && conc->Get(1) == 20 && conc->Get(2) == 100, "Concat: Boundary elements correct");
        
        delete conc;
        delete s1;
        delete s2;
    }

    // Concat Infinite Test
    {
        auto ruleInf = [](const LazySequence<int>* s) -> int { return static_cast<int>(s->GetMaterializedCount() + 1); };
        auto ruleFin = [](const LazySequence<int>* s) -> int { return 50; };
        LazySequence<int>* inf = new LazySequence<int>(ruleInf, Cardinal::Infinity());
        LazySequence<int>* fin = new LazySequence<int>(ruleFin, Cardinal(1));
        
        LazySequence<int>* concInf = static_cast<LazySequence<int>*>(fin->Concat(inf));
        test(concInf->GetCardinalLength().IsInfinite(), "Concat: Finite + Infinite remains infinite");
        test(concInf->Get(0) == 50 && concInf->Get(1) == 1, "Concat: Transitions correctly");
        
        delete concInf;
        delete fin;
        delete inf;
    }

    // GetSubsequence Test
    {
        auto ruleSub = [](const LazySequence<int>* s) -> int { return static_cast<int>(s->GetMaterializedCount() * 10); };
        LazySequence<int>* seq = new LazySequence<int>(ruleSub, Cardinal(10));
        LazySequence<int>* sub = static_cast<LazySequence<int>*>(seq->GetSubsequence(2, 5));
        test(sub->GetLength() == 4, "GetSubsequence: Length matches range");
        test(sub->Get(0) == 20 && sub->Get(3) == 50, "GetSubsequence: Values correct");
        delete sub;
        delete seq;
    }

    std::cout << ">>> Lazy operations tests finished.\n";
}

inline void testMoveSemantics()
{
    section("Move Semantics Tests");

    // --- MutableArraySequence ---
    {
        int arr[] = {10, 20, 30};
        MutableArraySequence<int> src(arr, 3);
        MutableArraySequence<int> dst(std::move(src));
        test(dst.GetLength() == 3 && dst.Get(2) == 30, "Move: ArraySeq constructor transfers data");
        test(src.GetLength() == 0, "Move: ArraySeq source cleared safely");
    }
    {
        int arr[] = {5, 15};
        MutableArraySequence<int> src(arr, 2);
        MutableArraySequence<int> dst;
        dst = std::move(src);
        test(dst.GetLength() == 2 && dst.GetFirst() == 5, "Move: ArraySeq assignment transfers data");
        test(src.GetLength() == 0, "Move: ArraySeq source cleared after assignment");
    }

    // --- Deque ---
    {
        int arr[] = {1, 2, 3};
        Deque<int> src(arr, 3);
        Deque<int> dst(std::move(src));
        test(dst.GetLength() == 3 && dst[0] == 1 && dst[2] == 3, "Move: Deque constructor transfers data");
        test(dst.IsEmpty() == false, "Move: Deque destination not empty");
    }
    {
        Deque<int> src;
        src.PushBack(10); src.PushBack(20); src.PushBack(30);
        Deque<int> dst;
        dst = std::move(src);
        test(dst.GetLength() == 3 && dst[1] == 20, "Move: Deque assignment transfers data");
        test(src.GetLength() == 0, "Move: Deque source empty after assignment");
    }
    {
        // Проверка корректности работы при возврате из функций
        Deque<int> res = Deque<int>::Range(5, 8);
        test(res.GetLength() == 4 && res[0] == 5 && res[3] == 8, "Move: Static Range factory works correctly");
    }

    // --- LazySequence ---
    {
        auto rule = [](const LazySequence<int>* s) -> int {
            size_t c = s->GetMaterializedCount();
            return static_cast<int>(c * 10 + 10);
        };
        LazySequence<int> src(rule, Cardinal(3));
        src.Get(1); // Материализуем элементы 0 и 1
        LazySequence<int> dst(std::move(src));
        test(dst.GetLength() == 3, "Move: LazySeq constructor preserves length");
        test(dst.GetMaterializedCount() == 2, "Move: LazySeq preserves materialization state");
        test(dst.Get(0) == 10 && dst.Get(1) == 20, "Move: LazySeq cache transferred correctly");
        test(src.GetLength() == 0, "Move: LazySeq source length becomes 0");
    }
    {
        auto rule = [](const LazySequence<int>* s) -> int {
            size_t c = s->GetMaterializedCount();
            return static_cast<int>(c * 5);
        };
        LazySequence<int> src(rule, Cardinal(2));
        LazySequence<int> dst;
        dst = std::move(src);
        test(dst.GetLength() == 2, "Move: LazySeq assignment transfers state");
        test(dst.Get(0) == 0 && dst.Get(1) == 5, "Move: LazySeq generates correctly after move");
    }

    std::cout << ">>> Move semantics tests finished.\n";
}

#endif