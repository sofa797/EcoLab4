#ifndef MEMORY_MANAGER_UNIT_TEST_H
#define MEMORY_MANAGER_UNIT_TEST_H

#include "IEcoMemoryAllocator1.h"
#include "IEcoMemoryManager1.h"
#include <stdint.h>

typedef struct MemoryManagerTestResults {
    int16_t memorymanagerTestResult;
    int16_t test1Result;
    int16_t test2Result;
    int16_t test3Result;
    int16_t test4Result;
    int16_t test5Result;
    int16_t test6Result;
    int16_t test7Result;
    uint32_t firstFailLine;
} MemoryManagerTestResults;

int16_t RunMemoryManagerUnitTests(
    IEcoMemoryAllocator1* pIMem,
    IEcoMemoryManager1* pIMemMgr,
    MemoryManagerTestResults* results
);

uint32_t MemoryManagerFormatFailLine(
    const MemoryManagerTestResults* results,
    char_t* buffer
);

#endif
