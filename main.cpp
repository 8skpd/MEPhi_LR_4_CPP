#include <iostream>
#include <iomanip>
#include <chrono>
#include <random>
#include <fstream>
#include "Exceptions.h"
#include "Cardinal.h"
#include "Option.h"
#include "DynamicArray.h"
#include "Sequence.h"
#include "ArraySequence.h"
#include "LazySequence.h"
#include "Streams.h"
#include "StreamSorter.h"
#include "Generator.h"

static int passed = 0;
static int failed = 0;

void test(bool cond, const std::string& desc)
{
    if (cond)
    {
        std::cout << "[PASS] " << desc << "\n";
        passed++;
    }
    else
    {
        std::cout << "[FAIL] " << desc << "\n";
        failed++;
    }
}

void section(const std::string& t)
{
    std::cout << "\n--- " << t << " ---\n";
}

void testCardinal()
{
    section("Cardinal");
    test(Cardinal(5).GetValue() == 5, "Finite value");
    test(Cardinal::Infinity().IsInfinite(), "Infinite flag");
    test(Cardinal(10) < Cardinal::Infinity(), "Comparison with infinity");
}

void testLazySequence()
{
    section("LazySequence");
    auto fibRule = [](const Sequence<int>* seq) -> int
    {
        size_t cnt = seq->GetMaterializedCount();
        if (cnt == 0) return 1;
        if (cnt == 1) return 1;
        return seq->Get(cnt - 1) + seq->Get(cnt - 2);
    };
    LazySequence<int>* fib = new LazySequence<int>(fibRule, Cardinal::Infinity());
    std::cout << fib->Get(0);
    test(fib->GetCardinalLength().IsInfinite(), "Fib infinite");
    test(fib->Get(0) == 1 && fib->Get(1) == 1 && fib->Get(9) == 55, "Fib values correct");
    test(fib->GetMaterializedCount() == 10, "Memoization count");
    delete fib;
}

void testStreams()
{
    section("Streams");
    int arr[] = {10, 20, 30};
    Sequence<int>* seq = new MutableArraySequence<int>(arr, 3);
    ReadOnlyStream<int> rs(seq);
    rs.Open();
    test(rs.Read() == 10, "Read first element");
    test(rs.GetPosition() == 1, "Position updated");
    test(rs.IsCanGoBack(), "GoBack supported");
    rs.Close();
    delete seq;
}

void testWriteOnlyStream()
{
    section("WriteOnlyStream Tests");

    {
        WriteOnlyStream<int> ws;
        ws.Open();
        test(ws.GetPosition() == 0, "WriteStream: Initial position 0");

        ws.Write(10);
        ws.Write(20);
        ws.Write(30);
        test(ws.GetPosition() == 3, "WriteStream: Position after 3 writes");

        const DynamicArray<int>& buf = ws.GetBuffer();
        test(buf.GetSize() == 3, "WriteStream: Buffer size matches writes");
        test(buf.Get(0) == 10 && buf.Get(1) == 20 && buf.Get(2) == 30, "WriteStream: Buffer content correct");
        ws.Close();
    }

    {
        WriteOnlyStream<int> ws;
        bool threw = false;
        try { ws.Write(5); } catch (...) { threw = true; }
        test(threw, "WriteStream: Throws when not open");
    }

    {
        WriteOnlyStream<int> ws;
        ws.Open();
        ws.Close();
        bool threw = false;
        try { ws.Write(5); } catch (...) { threw = true; }
        test(threw, "WriteStream: Throws when closed");
    }

    {
        std::string tmpFile = "ws_test.tmp";
        WriteOnlyStream<int> ws(tmpFile);
        ws.Open();
        ws.Write(100);
        ws.Write(200);
        ws.Close();

        std::ifstream in(tmpFile);
        int v1 = 0;
        int v2 = 0;
        if (in.is_open())
        {
            in >> v1;
            in >> v2;
            in.close();
        }
        std::remove(tmpFile.c_str());

        test(v1 == 100 && v2 == 200, "WriteStream: File output verified");
    }

    {
        WriteOnlyStream<int> ws;
        ws.Open();
        ws.Close();
        test(ws.GetPosition() == 0, "WriteStream: Position 0 after empty close");
        test(ws.GetBuffer().GetSize() == 0, "WriteStream: Empty buffer after close");
    }

    std::cout << ">>> WriteOnlyStream tests finished.\n";
}

void testSorter()
{
    section("Sorter");
    int arr[] = {5, 2, 8, 1, 9};
    Sequence<int>* seq = new MutableArraySequence<int>(arr, 5);
    StreamSorter<int> sorter(100);
    Sequence<int>* sorted = sorter.SortSequence(seq);
    test(sorted->GetLength() == 5, "Length preserved");
    test(sorted->Get(0) == 1 && sorted->Get(4) == 9, "Sorted ascending");
    delete seq;
    delete sorted;
}

void manualMode()
{
    section("Manual Input");
    int n;
    std::cout << "Enter count: ";
    std::cin >> n;
    int* a = new int[n];
    std::cout << "Enter elements: ";
    for (int i = 0; i < n; ++i) std::cin >> a[i];
    Sequence<int>* s = new MutableArraySequence<int>(a, n);
    StreamSorter<int> sort;
    auto t1 = std::chrono::high_resolution_clock::now();
    Sequence<int>* r = sort.SortSequence(s);
    auto t2 = std::chrono::high_resolution_clock::now();
    std::cout << "Sorted: ";
    for (int i = 0; i < r->GetLength() && i < 10; ++i) std::cout << r->Get(i) << " ";
    std::cout << "\nTime: " << std::chrono::duration<double, std::milli>(t2 - t1).count() << " ms\n";
    delete[] a;
    delete s;
    delete r;
}


void testGenerator()
{
    section("Generator Tests");

    {
        std::function<int(const Sequence<int>*)> rule = [](const Sequence<int>* s) -> int
        {
            size_t cnt = s->GetMaterializedCount();
            return (cnt == 0) ? 10 : s->Get(cnt - 1) + 5;
        };

        LazySequence<int>* seq = new LazySequence<int>(rule, Cardinal(3));
        Generator<int> gen(seq, rule, Cardinal(3));

        test(gen.HasNext(), "Generator: HasNext true at start");
        test(gen.GetCurrentIndex() == 0, "Generator: Initial index is 0");

        Option<int> val1 = gen.TryGetNext();
        test(val1.IsSome(), "Generator: TryGetNext returns Some");
        test(val1.GetValue() == 10, "Generator: First value correct");

        Option<int> val2 = gen.TryGetNext();
        test(val2.GetValue() == 15, "Generator: Second value correct");

        gen.Reset();
        test(gen.GetCurrentIndex() == 0, "Generator: Reset restores index to 0");
        test(gen.HasNext(), "Generator: HasNext true after reset");

        delete seq;
    }

    {
        std::function<int(const Sequence<int>*)> rule = [](const Sequence<int>* s) -> int
        {
            size_t cnt = s->GetMaterializedCount();
            return (cnt == 0) ? 1 : s->Get(cnt - 1) * 2;
        };

        LazySequence<int>* infSeq = new LazySequence<int>(rule, Cardinal::Infinity());
        Generator<int> gen(infSeq, rule, Cardinal(4));

        int sum = 0;
        for (int i = 0; i < 5; ++i)
        {
            if (gen.HasNext()) sum += gen.GetNext();
        }

        test(sum == 15, "Generator: Sum matches 1+2+4+8 = 15");
        test(gen.HasNext() == false, "Generator: HasNext false after reaching limit");

        Option<int> empty = gen.TryGetNext();
        test(empty.IsNone(), "Generator: TryGetNext returns None when exhausted");

        delete infSeq;
    }

    {
        LazySequence<int>* emptySeq = new LazySequence<int>();

        Generator<int> gen(emptySeq, [](const Sequence<int>*) -> int { return 0; }, Cardinal(0));

        test(gen.HasNext() == false, "Generator: HasNext false for zero cardinal");
        test(gen.GetCurrentIndex() == 0, "Generator: Index remains 0 for empty");

        delete emptySeq;
    }

    {
        std::function<int(const Sequence<int>*)> rule = [](const Sequence<int>* s) -> int
        {
            size_t cnt = s->GetMaterializedCount();
            return (cnt == 0) ? 5 : s->Get(cnt - 1) + 10;
        };

        LazySequence<int>* seq = new LazySequence<int>(rule, Cardinal(3));
        Generator<int> gen(seq, rule, Cardinal(3));

        test(seq->GetMaterializedCount() == 0, "Generator: None materialized initially");
        gen.GetNext();
        test(seq->GetMaterializedCount() == 1, "Generator: GetNext triggers materialization");
        gen.GetNext();
        test(seq->GetMaterializedCount() == 2, "Generator: Subsequent calls continue materializing");

        delete seq;
    }

    std::cout << ">>> Generator tests finished.\n";
}

void testLazyOperations()
{
    section("LazySequence Operations: InsertAt, Concat, GetSubsequence");

{
        auto rule = [](const Sequence<int>* s) -> int
        {
            size_t c = s->GetMaterializedCount();
            return static_cast<int>(c * 10 + 10);
        };
        LazySequence<int>* base = new LazySequence<int>(rule, Cardinal(3));
        test(base->GetMaterializedCount() == 0, "InsertAt: Base starts empty");

        auto inserted = base->InsertAt(15, 1);
        test(inserted->GetMaterializedCount() == 0, "InsertAt: Result starts empty (lazy)");
        test(base->GetMaterializedCount() == 0, "InsertAt: Base still empty after insert");
        test(inserted->GetLength() == 4, "InsertAt: Length increased correctly");

        // Запрашиваем элемент с индексом 2. Это должно запустить материализацию
        // элементов 0, 1 и 2.
        int val = inserted->Get(2);
        test(val == 20, "InsertAt: Correct value computed at index 2");
        
        // Проверяем, что материализация произошла
        test(inserted->GetMaterializedCount() >= 3, "InsertAt: Materializes on demand");
        

        delete base;
        delete inserted;
    }

    {
        LazySequence<int>* empty = new LazySequence<int>();
        auto res = empty->InsertAt(42, 0);
        test(res->GetLength() == 1, "InsertAt: Works on empty sequence");
        test(res->Get(0) == 42, "InsertAt: Single element correct");
        delete empty;
        delete res;
    }

    {
        auto rule1 = [](const Sequence<int>* s) -> int { return static_cast<int>(s->GetMaterializedCount() * 10 + 10); };
        auto rule2 = [](const Sequence<int>* s) -> int { return static_cast<int>(s->GetMaterializedCount() * 100 + 100); };
        LazySequence<int>* s1 = new LazySequence<int>(rule1, Cardinal(2));
        LazySequence<int>* s2 = new LazySequence<int>(rule2, Cardinal(3));
        test(s1->GetMaterializedCount() == 0, "Concat: s1 starts empty");
        test(s2->GetMaterializedCount() == 0, "Concat: s2 starts empty");

        auto conc = s1->Concat(s2);
        test(conc->GetMaterializedCount() == 0, "Concat: No materialization at creation");
        test(conc->GetLength() == 5, "Concat: Total length matches");
        test(conc->Get(0) == 10 && conc->Get(1) == 20 && conc->Get(2) == 100, "Concat: Boundary elements correct");

        conc->Get(1);
        conc->Get(3);
        test(conc->GetMaterializedCount() == 4, "Concat: Partial materialization works");

        delete s1;
        delete s2;
        delete conc;
    }

    {
        auto ruleInf = [](const Sequence<int>* s) -> int { return static_cast<int>(s->GetMaterializedCount() + 1); };
        auto ruleFin = [](const Sequence<int>* s) -> int { return 50; };
        LazySequence<int>* inf = new LazySequence<int>(ruleInf, Cardinal::Infinity());
        LazySequence<int>* fin = new LazySequence<int>(ruleFin, Cardinal(1));
        auto concInf = fin->Concat(inf);

        test(concInf->GetCardinalLength().IsInfinite(), "Concat: Finite + Infinite remains infinite");
        test(concInf->Get(0) == 50, "Concat: Accesses finite part first");
        test(concInf->Get(1) == 1, "Concat: Transitions to infinite part");
        delete fin;
        delete inf;
        delete concInf;
    }

    {
        auto ruleSub = [](const Sequence<int>* s) -> int { return static_cast<int>(s->GetMaterializedCount() * 10); };
        LazySequence<int>* seq = new LazySequence<int>(ruleSub, Cardinal(10));
        auto sub = seq->GetSubsequence(2, 5);
        test(sub->GetLength() == 4, "GetSubsequence: Length matches range");
        test(sub->Get(0) == 20 && sub->Get(3) == 50, "GetSubsequence: Values shifted correctly");
        test(sub->GetMaterializedCount() == 4, "GetSubsequence: Materializes requested slice");
        delete seq;
        delete sub;
    }

    {
        int arr[] = {1, 2, 3};
        LazySequence<int>* seq = new LazySequence<int>(arr, 3);
        bool caughtNegative = false;
        bool caughtOOB = false;
        bool caughtRange = false;
        try { seq->InsertAt(99, -1); } catch (...) { caughtNegative = true; }
        try { seq->InsertAt(99, 4); } catch (...) { caughtOOB = true; }
        try { seq->GetSubsequence(2, 1); } catch (...) { caughtRange = true; }
        test(caughtNegative, "InsertAt: Throws on negative index");
        test(caughtOOB, "InsertAt: Throws on out of bounds index");
        test(caughtRange, "GetSubsequence: Throws when start > end");
        delete seq;
    }

    std::cout << ">>> Lazy operations tests finished.\n";
}

int main()
{
    int ch;
    do
    {
        std::cout << "\n1. Auto Tests\n2. Manual Sort\n3. Large Scale (100k)\n4. Exit\nChoice: ";
        std::cin >> ch;
        if (ch == 1)
        {
            testCardinal();
            testLazySequence();
            testStreams();
            testWriteOnlyStream();
            testSorter();
            testGenerator();
            testLazyOperations();
            std::cout << "\nPassed: " << passed << ", Failed: " << failed << "\n";
        }
        else if (ch == 2) manualMode();
        else if (ch == 3)
        {
            section("Large Scale");
            const int SZ = 100000;
            int* a = new int[SZ];
            std::mt19937 gen(42);
            std::uniform_int_distribution<> dis(0, 1000000);
            for (int i = 0; i < SZ; ++i) a[i] = dis(gen);
            Sequence<int>* s = new MutableArraySequence<int>(a, SZ);
            StreamSorter<int> sort(SZ / 10);
            auto t1 = std::chrono::high_resolution_clock::now();
            Sequence<int>* r = sort.SortSequence(s);
            auto t2 = std::chrono::high_resolution_clock::now();
            std::cout << "100k sorted in " << std::chrono::duration<double, std::milli>(t2 - t1).count() << " ms\n";
            delete[] a;
            delete s;
            delete r;
        }
    }
    while (ch != 4);
    return 0;
}