#include <iostream>
#include <iomanip>
#include <chrono>
#include <random>
#include <fstream>
#include <string>
#include <utility>

#include "Exceptions.h"
#include "Cardinal.h"
#include "Option.h"
#include "DynamicArray.h"
#include "Sequence.h"
#include "ArraySequence.h"
#include "LazySequence.h"
#include "Streams.h"
#include "StreamSorter.h"
#include "SortedStreams.h"
#include "Generator.h"
#include "Deque.h"

#include "tests_sequences.h"
#include "tests_io_sorters.h"
#include "demo_streams.h"

int passed = 0;
int failed = 0;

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

int main()
{
    int ch = 0;
    do
    {
        std::cout << "\n1. Auto Tests\n2. Stream Pipeline Demo\n3. Manual Sort\n4. Large Scale (100k)\n5. Exit\nChoice: ";
        std::cin >> ch;
        if (ch == 1)
        {
            testCardinal();
            testLazySequence();
            testGenerator();
            testLazyOperations();
            testStreams();
            testWriteOnlyStream();
            testSerializers();
            testSorter();
            testDeque();
            testMoveSemantics();
            testSortedStreams();
            std::cout << "\nPassed: " << passed << ", Failed: " << failed << "\n";
        }
        else if (ch == 2) demoStreamPipeline();
        else if (ch == 3) manualMode();
        else if (ch == 4) demoLargeScale();
    }
    while (ch < 5 && ch >= 1);
    return 0;
}