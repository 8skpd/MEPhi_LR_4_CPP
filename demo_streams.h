#ifndef DEMO_STREAMS_H
#define DEMO_STREAMS_H

#include <iostream>
#include <fstream>
#include <string>
#include <chrono>
#include <random>
#include "Sequence.h"
#include "ArraySequence.h"
#include "Streams.h"
#include "StreamSorter.h"

inline void demoStreamPipeline()
{
    std::cout << "\n--- Stream Pipeline Demo (Console -> File) ---\n";
    std::cout << "Enter integers (enter 0 to stop):\n";

    int val = 0;
    int count = 0;
    int capacity = 100;
    int* buffer = new int[capacity];

    while (std::cin >> val && val != 0)
    {
        if (count == capacity)
        {
            capacity *= 2;
            int* temp = new int[capacity];
            for (int i = 0; i < count; ++i) temp[i] = buffer[i];
            delete[] buffer;
            buffer = temp;
        }
        buffer[count++] = val;
    }

    if (count == 0)
    {
        std::cout << "No data entered.\n";
        delete[] buffer;
        return;
    }

    Sequence<int>* dataSource = new MutableArraySequence<int>(buffer, count);
    delete[] buffer;

    std::string outputFilename = "output.txt";
    ReadOnlyStream<int> readStream(dataSource);
    WriteOnlyStream<int> writeStream(outputFilename);

    readStream.Open();
    writeStream.Open();

    std::cout << "Pipeline running...\n";
    while (!readStream.IsEndOfStream())
    {
        writeStream.Write(readStream.Read());
    }

    readStream.Close();
    writeStream.Close();
    delete dataSource;

    std::cout << "Pipeline finished. Data saved to '" << outputFilename << "'.\n";
}

inline void manualMode()
{
    std::cout << "\n--- Manual Sort ---\n";
    int n = 0;
    std::cout << "Enter count: ";
    std::cin >> n;

    if (n <= 0)
    {
        std::cout << "Invalid count.\n";
        return;
    }

    int* a = new int[n];
    std::cout << "Enter elements: ";
    for (int i = 0; i < n; ++i) std::cin >> a[i];

    Sequence<int>* seq = new MutableArraySequence<int>(a, n);
    StreamSorter<int> sorter;
    auto start = std::chrono::high_resolution_clock::now();
    Sequence<int>* sorted = sorter.SortSequence(seq);
    auto end = std::chrono::high_resolution_clock::now();

    std::cout << "Sorted: ";
    int limit = (n < 10) ? n : 10;
    for (int i = 0; i < limit; ++i) std::cout << sorted->Get(i) << " ";
    std::cout << "\nTime: " << std::chrono::duration<double, std::milli>(end - start).count() << " ms\n";

    delete[] a;
    delete seq;
    delete sorted;
}

inline void demoLargeScale()
{
    std::cout << "\n--- Large Scale Test (100k) ---\n";
    const int SZ = 100000;
    int* a = new int[SZ];
    std::mt19937 gen(42);
    std::uniform_int_distribution<> dis(0, 1000000);

    for (int i = 0; i < SZ; ++i) a[i] = dis(gen);

    Sequence<int>* seq = new MutableArraySequence<int>(a, SZ);
    StreamSorter<int> sorter(SZ / 10);

    std::cout << "Sorting...\n";
    auto start = std::chrono::high_resolution_clock::now();
    Sequence<int>* sorted = sorter.SortSequence(seq);
    auto end = std::chrono::high_resolution_clock::now();

    std::cout << "Completed in " << std::chrono::duration<double, std::milli>(end - start).count() << " ms\n";

    delete[] a;
    delete seq;
    delete sorted;
}

#endif