#ifndef TESTS_IO_H
#define TESTS_IO_H

#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include "Streams.h"
#include "StreamSorter.h"
#include "Deque.h"

extern int passed;
extern int failed;
void test(bool cond, const std::string& desc);
void section(const std::string& t);

inline void testStreams()
{
    section("ReadOnlyStream Tests");
    {
        int arr[] = {10, 20, 30};
        Sequence<int>* seq = new MutableArraySequence<int>(arr, 3);
        ReadOnlyStream<int> rs(seq);
        rs.Open();
        test(rs.Read() == 10, "Stream: Read first");
        test(rs.GetPosition() == 1, "Stream: Position updated");
        test(rs.IsCanGoBack(), "Stream: GoBack supported");
        test(rs.GoBack() == 10, "Stream: GoBack value correct");
        test(rs.GetPosition() == 0, "Stream: Position restored");
        test(rs.Seek(2) == 2, "Stream: Seek works in memory");
        rs.Close(); delete seq;
    }
    {
        std::string tmpFile = "rs_test.tmp";
        std::ofstream out(tmpFile); out << "100 200"; out.close();
        ReadOnlyStream<int> rs(tmpFile);
        rs.Open();
        test(rs.Read() == 100, "Stream: File read first");
        test(rs.Read() == 200, "Stream: File read second");
        test(rs.IsEndOfStream(), "Stream: EOF detected");
        rs.Close(); std::remove(tmpFile.c_str());
    }
}

inline void testWriteOnlyStream()
{
    section("WriteOnlyStream Tests");
    {
        WriteOnlyStream<int> ws; ws.Open();
        test(ws.GetPosition() == 0, "Write: Init pos 0");
        ws.Write(10); ws.Write(20);
        test(ws.GetPosition() == 2, "Write: Pos after writes");
        test(ws.GetBuffer().GetLength() == 2, "Write: Deque length matches");
        ws.Close();
    }
    {
        std::string tmpFile = "ws_test.tmp";
        WriteOnlyStream<int> ws(tmpFile); ws.Open();
        ws.Write(42); ws.Write(84); ws.Close();
        std::ifstream in(tmpFile); int v1=0, v2=0;
        if(in.is_open()) { in >> v1 >> v2; in.close(); }
        std::remove(tmpFile.c_str());
        test(v1==42 && v2==84, "Write: File output verified");
    }
    {
        WriteOnlyStream<int> ws;
        bool threw = false; try { ws.Write(5); } catch(...) { threw = true; }
        test(threw, "Write: Throws when closed");
    }
}

inline void testSerializers()
{
    section("Deserializer & Serializer Tests");
    {
        std::string tmpFile = "test_round.txt";
        auto ser = [](int v) { return "<<" + std::to_string(v) + ">>"; };
        auto deser = [](const std::string& s) -> int {
            if(s.substr(0,2)=="<<" && s.substr(s.size()-2)==">>") return std::stoi(s.substr(2, s.size()-4));
            throw std::runtime_error("Format mismatch");
        };
        WriteOnlyStream<int> ws(tmpFile, ser); ws.Open();
        ws.Write(42); ws.Write(99); ws.Close();
        ReadOnlyStream<int> rs(tmpFile, deser); rs.Open();
        test(rs.Read()==42 && rs.Read()==99, "Ser/Deser: Roundtrip preserved");
        rs.Close(); std::remove(tmpFile.c_str());
    }
    {
        std::string tmpFile = "test_invalid.txt";
        std::ofstream out(tmpFile); out << "not_a_number"; out.close();
        ReadOnlyStream<int> rs(tmpFile); rs.Open();
        bool threw = false; try { rs.Read(); } catch(...) { threw = true; }
        test(threw, "Deser: Throws on invalid data");
        rs.Close(); std::remove(tmpFile.c_str());
    }
    std::cout << ">>> IO tests finished.\n";
}

inline void testSorter()
{
    section("StreamSorter Tests");
    {
        int arr[] = {5, 2, 8, 1, 9};
        Sequence<int>* seq = new MutableArraySequence<int>(arr, 5);
        StreamSorter<int> sorter(100);
        Sequence<int>* sorted = sorter.SortSequence(seq);
        test(sorted->GetLength() == 5, "Sorter: Length preserved");
        test(sorted->Get(0)==1 && sorted->Get(4)==9, "Sorter: Ascending correct");
        
        auto stats = sorter.GetStatistics();
        test(stats.totalElements == 5, "Sorter: Stats count correct");
        test(stats.comparisons > 0, "Sorter: Comparisons counted");
        delete seq; delete sorted;
    }
    {
        int arr[] = {3, 1, 2};
        Sequence<int>* seq = new MutableArraySequence<int>(arr, 3);
        StreamSorter<int> descSorter([](int a, int b){ return a > b; });
        Sequence<int>* res = descSorter.SortSequence(seq);
        test(res->Get(0)==3 && res->Get(2)==1, "Sorter: Custom comparator (descending)");
        delete seq; delete res;
    }
    {
        Sequence<int>* empty = new MutableArraySequence<int>();
        StreamSorter<int> sorter;
        Sequence<int>* res = sorter.SortSequence(empty);
        test(res->GetLength() == 0, "Sorter: Empty input handled");
        delete empty; delete res;
    }
}


inline void testSortedStreams()
{
    section("SortedStreams Tests");

    // 1. SortedReadOnlyStream из памяти
    {
        int arr[] = {5, 1, 9, 3, 7};
        Sequence<int>* seq = new MutableArraySequence<int>(arr, 5);
        SortedReadOnlyStream<int> srs(seq);
        srs.Open();
        test(srs.Read() == 1, "SortedRead: First element is min");
        test(srs.Read() == 3, "SortedRead: Second element correct");
        test(srs.Read() == 5, "SortedRead: Third element correct");
        test(srs.GetPosition() == 3, "SortedRead: Position tracks correctly");
        srs.Close(); delete seq;
    }

    // 2. SortedReadOnlyStream из файла
    {
        std::string tmpFile = "sorted_read.tmp";
        std::ofstream out(tmpFile); out << "9 2 7 1 4"; out.close();
        SortedReadOnlyStream<int> srs(tmpFile);
        srs.Open();
        test(srs.Read() == 1, "SortedReadFile: Sorted first");
        test(srs.Read() == 2, "SortedReadFile: Sorted second");
        test(srs.Seek(4) == 4, "SortedReadFile: Seek works");
        test(srs.Read() == 9, "SortedReadFile: Seek to last");
        srs.Close(); std::remove(tmpFile.c_str());
    }

    // 3. SortedWriteOnlyStream в память
    {
        SortedWriteOnlyStream<int> sws;
        sws.Open();
        sws.Write(5); sws.Write(1); sws.Write(9); sws.Write(3);
        test(sws.GetPosition() == 4, "SortedWrite: Position matches");
        const auto& buf = sws.GetSortedBuffer();
        test(buf[0]==1 && buf[1]==3 && buf[2]==5 && buf[3]==9, "SortedWrite: Buffer stays sorted");
        sws.Close();
    }

    // 4. SortedWriteOnlyStream в файл
    {
        std::string tmpFile = "sorted_write.tmp";
        SortedWriteOnlyStream<int> sws(tmpFile);
        sws.Open();
        sws.Write(10); sws.Write(2); sws.Write(8); sws.Write(5);
        sws.Close();

        std::ifstream in(tmpFile);
        int a, b, c, d;
        if (in.is_open()) { in >> a >> b >> c >> d; in.close(); }
        std::remove(tmpFile.c_str());
        test(a==2 && b==5 && c==8 && d==10, "SortedWriteFile: Output sorted");
    }

    std::cout << ">>> SortedStreams tests finished.\n";
}

#endif