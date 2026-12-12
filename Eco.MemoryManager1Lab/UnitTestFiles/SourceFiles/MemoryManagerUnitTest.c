#include "MemoryManagerUnitTest.h"

/* Запоминает строку первой проваленной проверки */
#define MM_MARK(r) \
    do { if ((r)->firstFailLine == 0) { (r)->firstFailLine = (uint32_t)__LINE__; } } while (0)

/* Провал проверки: общий итог, итог конкретного теста и строка ошибки */
#define MM_FAIL(r, field) \
    do { (r)->memorymanagerTestResult = -1; (r)->field = -1; MM_MARK(r); } while (0)

/* Куча восстановлена: нет занятых блоков, свободно столько же, сколько в начале */
static int HeapRestored(IEcoMemoryManager1* pIMemMgr, uint32_t initialFreeSize) {
    ECOMEMORYMANAGER1STATUS status = {0};
    return (pIMemMgr->pVTbl->get_Status(pIMemMgr, &status) &&
            status.usedBlocks == 0 &&
            status.freeSize == initialFreeSize) ? 1 : 0;
}

/* Заполнение и проверка блока шаблоном: байт k равен (base + k) */
static void FillPattern(void* p, uint32_t size, uint8_t base) {
    uint32_t k;
    for (k = 0; k < size; k++) {
        ((uint8_t*)p)[k] = (uint8_t)(base + k);
    }
}

static int CheckPattern(const void* p, uint32_t size, uint8_t base) {
    uint32_t k;
    for (k = 0; k < size; k++) {
        if (((const uint8_t*)p)[k] != (uint8_t)(base + k)) {
            return 0;
        }
    }
    return 1;
}

/* Два блока по blockSize; освобождаются в заданном порядке. После этого
 * слитый свободный блок должен вмещать requestSize. Возвращает 1, если да. */
static int MergeScenario(IEcoMemoryAllocator1* pIMem, uint32_t blockSize,
                         uint32_t requestSize, int freeFirstBlockFirst) {
    void* a = pIMem->pVTbl->Alloc(pIMem, blockSize);
    void* b = pIMem->pVTbl->Alloc(pIMem, blockSize);
    void* big;
    if (a == 0 || b == 0) {
        if (a != 0) { pIMem->pVTbl->Free(pIMem, a); }
        if (b != 0) { pIMem->pVTbl->Free(pIMem, b); }
        return 0;
    }
    if (freeFirstBlockFirst) {
        pIMem->pVTbl->Free(pIMem, a);
        pIMem->pVTbl->Free(pIMem, b);
    }
    else {
        pIMem->pVTbl->Free(pIMem, b);
        pIMem->pVTbl->Free(pIMem, a);
    }
    big = pIMem->pVTbl->Alloc(pIMem, requestSize);
    if (big == 0) {
        return 0;
    }
    pIMem->pVTbl->Free(pIMem, big);
    return 1;
}

int16_t RunMemoryManagerUnitTests(IEcoMemoryAllocator1* pIMem, IEcoMemoryManager1* pIMemMgr, MemoryManagerTestResults* results) {
    ECOMEMORYMANAGER1BLOCK usedBlocks[2] = {0};
    uint32_t usedBlockCount = 2;
    void* stressBlocks[16] = {0};
    uint32_t stressSizes[16] = {0};
    uint32_t i;
    uint32_t j;
    void* pTest1 = 0;
    void* pTest2 = 0;
    void* pTest3 = 0;
    void* pReallocTest = 0;
    void* pS1 = 0;
    void* pS2 = 0;
    void* pS3 = 0;
    void* pS4 = 0;
    void* pS5 = 0;
    uint32_t testSize = 0;
    uint32_t holeSize = 0;
    ECOMEMORYMANAGER1STATUS memoryStatus = {0};
    uint32_t initialFreeSize = 0;
    uint32_t mergeBlockSize = 0;
    uint32_t mergeRequestSize = 0;
    int16_t basicAllocChecks = 1;
    if (pIMem == 0 || pIMemMgr == 0 || results == 0) {
        return -1;
    }
    if (!pIMemMgr->pVTbl->get_Status(pIMemMgr, &memoryStatus)) {
        return -1;
    }
    initialFreeSize = memoryStatus.freeSize;
    results->memorymanagerTestResult = 0;
    results->test1Result = 1;
    results->test2Result = 1;
    results->test3Result = 1;
    results->test4Result = 1;
    results->test5Result = 1;
    results->test6Result = 1;
    results->test7Result = 1;
    results->firstFailLine = 0;


    /* Тест 1: выделение двух блоков */

    /* Проверка отказа при слишком большом запросе */
    if (pIMem->pVTbl->Alloc(pIMem, 0xFFFFFFFFU) != 0) {
        basicAllocChecks = -1;
        MM_MARK(results);
    }

    /* Проверка Alloc(0): нулевой размер не должен выделять память */
    if (pIMem->pVTbl->Alloc(pIMem, 0) != 0) {
        basicAllocChecks = -1;
        MM_MARK(results);
    }
    pTest1 = pIMem->pVTbl->Alloc(pIMem, 100);
    pTest2 = pIMem->pVTbl->Alloc(pIMem, 200);
    if (pTest1 == 0 || pTest2 == 0) {
        MM_FAIL(results, test1Result);
    }
    else {
        testSize = pIMem->pVTbl->RetrieveSize(pIMem, pTest1);
        if (testSize != 104 ||
            !pIMemMgr->pVTbl->get_UsedBlocks(pIMemMgr, usedBlocks, &usedBlockCount) ||
            usedBlockCount != 2 ||
            ((((uint64_t)usedBlocks[0].highAddr << 32) | usedBlocks[0].lowAddr) != (uint64_t)pTest1) ||
            ((((uint64_t)usedBlocks[1].highAddr << 32) | usedBlocks[1].lowAddr) != (uint64_t)pTest2) ||
            usedBlocks[0].size != 104 ||
            usedBlocks[1].size != 200) {
            MM_FAIL(results, test1Result);
        }
        /* Проверка недостаточной вместимости массива */
        usedBlockCount = 1;
        if (pIMemMgr->pVTbl->get_UsedBlocks(pIMemMgr, usedBlocks, &usedBlockCount) != 0 ||
            usedBlockCount != 2) {
            MM_FAIL(results, test1Result);
        }
        usedBlockCount = 2;
    }
    if (pTest1 != 0) { pIMem->pVTbl->Free(pIMem, pTest1); }
    if (pTest2 != 0) { pIMem->pVTbl->Free(pIMem, pTest2); }


    /* Тест 2: проверка слияния свободных блоков в обоих направлениях */

    /* Размеры выбираются относительно доступной памяти */
    mergeBlockSize = (initialFreeSize / 4U) & ~7U;
    mergeRequestSize = mergeBlockSize * 2U;
    if (mergeBlockSize < 64U) {
        MM_FAIL(results, test2Result);
    }
    else {
        /* Сценарий 1: освобождение слева направо */
        if (!MergeScenario(pIMem, mergeBlockSize, mergeRequestSize, 1)) {
            MM_FAIL(results, test2Result);
        }
        /* Сценарий 2: освобождение справа налево */
        if (!MergeScenario(pIMem, mergeBlockSize, mergeRequestSize, 0)) {
            MM_FAIL(results, test2Result);
        }
    }
    if (!HeapRestored(pIMemMgr, initialFreeSize)) {
        MM_FAIL(results, test2Result);
    }


    /* Тест 3: защита от повторного освобождения */
    pTest3 = pIMem->pVTbl->Alloc(pIMem, 100);
    if (pTest3 == 0) {
        MM_FAIL(results, test3Result);
    }
    else {
        pIMem->pVTbl->Free(pIMem, pTest3);
        if (pIMem->pVTbl->RetrieveSize(pIMem, pTest3) != 0) {
            MM_FAIL(results, test3Result);
        }
        /* Повторное освобождение того же блока */
        pIMem->pVTbl->Free(pIMem, pTest3);
        /* Проверка целостности кучи после двойного Free */
        if (!HeapRestored(pIMemMgr, initialFreeSize)) {
            MM_FAIL(results, test3Result);
        }
        pTest1 = pIMem->pVTbl->Alloc(pIMem, 100);
        if (pTest1 == 0) {
            MM_FAIL(results, test3Result);
        }
        else {
            pIMem->pVTbl->Free(pIMem, pTest1);
        }
    }


    /* Тест 4: проверка Realloc */

    /* Сценарий 1: расширение блока на месте (справа свободное место) */
    pTest1 = pIMem->pVTbl->Alloc(pIMem, 100);
    if (pTest1 == 0) {
        MM_FAIL(results, test4Result);
    }
    else {
        FillPattern(pTest1, 100, 3);
        pReallocTest = pIMem->pVTbl->Realloc(pIMem, pTest1, 200);
        if (pReallocTest == 0 ||
            pReallocTest != pTest1 ||                                   /* указатель не должен измениться */
            !CheckPattern(pReallocTest, 100, 3) ||
            pIMem->pVTbl->RetrieveSize(pIMem, pReallocTest) < 200) {
            MM_FAIL(results, test4Result);
        }
        if (pReallocTest != 0) { pIMem->pVTbl->Free(pIMem, pReallocTest); }
        else { pIMem->pVTbl->Free(pIMem, pTest1); }
    }
    /* Сценарий 2: расширение блока с переносом (справа занятый блок) */
    pTest1 = pIMem->pVTbl->Alloc(pIMem, 64);
    pTest2 = pIMem->pVTbl->Alloc(pIMem, 64);
    if (pTest1 == 0 || pTest2 == 0) {
        MM_FAIL(results, test4Result);
        if (pTest1 != 0) { pIMem->pVTbl->Free(pIMem, pTest1); }
        if (pTest2 != 0) { pIMem->pVTbl->Free(pIMem, pTest2); }
    }
    else {
        FillPattern(pTest1, 64, 10);
        pReallocTest = pIMem->pVTbl->Realloc(pIMem, pTest1, 256);
        if (pReallocTest == 0 ||
            pReallocTest == pTest1 ||                                   /* блок обязан переехать */
            pIMem->pVTbl->RetrieveSize(pIMem, pReallocTest) < 256 ||
            !CheckPattern(pReallocTest, 64, 10)) {                      /* все 64 байта сохранены */
            MM_FAIL(results, test4Result);
        }
        if (pReallocTest != 0) { pIMem->pVTbl->Free(pIMem, pReallocTest); }
        else { pIMem->pVTbl->Free(pIMem, pTest1); }
        pIMem->pVTbl->Free(pIMem, pTest2);
    }
    if (!HeapRestored(pIMemMgr, initialFreeSize)) {
        MM_FAIL(results, test4Result);
    }


    /* Тест 5: стресс-тест выделения и освобождения памяти */

    /* Выделение 16 блоков разного размера */
    for (i = 0; i < 16; i++) {
        stressSizes[i] = 32U + i * 13U;
        stressBlocks[i] = pIMem->pVTbl->Alloc(pIMem, stressSizes[i]);
        if (stressBlocks[i] == 0) {
            MM_FAIL(results, test5Result);
            break;
        }
        /* Заполнение блока проверочным шаблоном */
        for (j = 0; j < stressSizes[i]; j++) {
            ((uint8_t*)stressBlocks[i])[j] = (uint8_t)(i + j);
        }
    }
    /* Проверка сохранности данных */
    if (results->test5Result == 1) {
        for (i = 0; i < 16; i++) {
            for (j = 0; j < stressSizes[i]; j++) {
                if (((uint8_t*)stressBlocks[i])[j] != (uint8_t)(i + j)) {
                    MM_FAIL(results, test5Result);
                    break;
                }
            }
            if (results->test5Result == -1) {
                break;
            }
        }
    }
    /* Освобождение блоков в перемешанном порядке */
    for (i = 0; i < 16; i++) {
        uint32_t index = (i * 5U) % 16U;
        if (stressBlocks[index] != 0) {
            pIMem->pVTbl->Free(pIMem, stressBlocks[index]);
            stressBlocks[index] = 0;
        }
    }
    if (!HeapRestored(pIMemMgr, initialFreeSize)) {
        MM_FAIL(results, test5Result);
    }


    /* Тест 6: сценарий со слайдов 12-21 лекции 10 (p1...p5) */
    pS1 = pIMem->pVTbl->Alloc(pIMem, 30);
    pS2 = pIMem->pVTbl->Alloc(pIMem, 10);
    pS3 = pIMem->pVTbl->Alloc(pIMem, 40);
    if (pS1 == 0 || pS2 == 0 || pS3 == 0 ||
        !((uint64_t)pS1 < (uint64_t)pS2 && (uint64_t)pS2 < (uint64_t)pS3)) {
        MM_FAIL(results, test6Result);
    }
    pIMem->pVTbl->Free(pIMem, pS2);
    pS4 = pIMem->pVTbl->Alloc(pIMem, 60);
    /* p4 не помещается в дырку p2 и должен лечь после p3 */
    if (pS4 == 0 || (uint64_t)pS4 < (uint64_t)pS3) {
        MM_FAIL(results, test6Result);
    }
    pIMem->pVTbl->Free(pIMem, pS3);              /* сливается с дыркой p2 слева */
    pS5 = pIMem->pVTbl->Alloc(pIMem, 20);
    /* p5 занимает слитую дырку на месте p2 (слайд 18) */
    if (pS5 != pS2) {
        MM_FAIL(results, test6Result);
    }
    pIMem->pVTbl->Free(pIMem, pS1);
    pIMem->pVTbl->Free(pIMem, pS4);
    pIMem->pVTbl->Free(pIMem, pS5);
    if (!HeapRestored(pIMemMgr, initialFreeSize)) {
        MM_FAIL(results, test6Result);
    }


    /* Тест 7: деление блока и отдача блока целиком */
    pTest1 = pIMem->pVTbl->Alloc(pIMem, 100);
    pTest2 = pIMem->pVTbl->Alloc(pIMem, 8);      /* ограничитель справа */
    if (pTest1 == 0 || pTest2 == 0) {
        MM_FAIL(results, test7Result);
        if (pTest1 != 0) { pIMem->pVTbl->Free(pIMem, pTest1); }
        if (pTest2 != 0) { pIMem->pVTbl->Free(pIMem, pTest2); }
    }
    else {
        holeSize = pIMem->pVTbl->RetrieveSize(pIMem, pTest1);
        pIMem->pVTbl->Free(pIMem, pTest1);

        /* Остаток 40 байт меньше порога деления (48): блок отдаётся целиком */
        pTest3 = pIMem->pVTbl->Alloc(pIMem, holeSize - 40U);
        if (pTest3 != pTest1 ||
            pIMem->pVTbl->RetrieveSize(pIMem, pTest3) != holeSize) {
            MM_FAIL(results, test7Result);
        }
        if (pTest3 != 0) { pIMem->pVTbl->Free(pIMem, pTest3); }

        /* Остаток ровно 48 байт: блок делится */
        pTest3 = pIMem->pVTbl->Alloc(pIMem, holeSize - 48U);
        if (pTest3 != pTest1 ||
            pIMem->pVTbl->RetrieveSize(pIMem, pTest3) != holeSize - 48U) {
            MM_FAIL(results, test7Result);
        }
        else {
            /* Остаток встал на место сразу за блоком: Alloc(24) займёт его целиком */
            pReallocTest = pIMem->pVTbl->Alloc(pIMem, 24);
            if (pReallocTest != (void*)((uint8_t*)pTest3 + holeSize - 24U)) {
                MM_FAIL(results, test7Result);
            }
            if (pReallocTest != 0) { pIMem->pVTbl->Free(pIMem, pReallocTest); }
        }
        if (pTest3 != 0) { pIMem->pVTbl->Free(pIMem, pTest3); }
        pIMem->pVTbl->Free(pIMem, pTest2);
    }
    if (!HeapRestored(pIMemMgr, initialFreeSize)) {
        MM_FAIL(results, test7Result);
    }


    /* Итоговый результат */
    results->memorymanagerTestResult =
        (basicAllocChecks == 1 &&
         results->test1Result == 1 &&
         results->test2Result == 1 &&
         results->test3Result == 1 &&
         results->test4Result == 1 &&
         results->test5Result == 1 &&
         results->test6Result == 1 &&
         results->test7Result == 1) ? 1 : -1;

    return 0;
}

uint32_t MemoryManagerFormatFailLine(const MemoryManagerTestResults* results, char_t* buffer) {
    static const char_t prefix[] = "FIRST FAIL: LINE ";
    uint32_t n = 0;
    uint32_t d = 0;
    uint32_t v;
    char_t digits[12];
    if (results == 0 || buffer == 0 || results->firstFailLine == 0) {
        return 0;
    }
    for (n = 0; prefix[n] != 0; n++) {
        buffer[n] = prefix[n];
    }
    v = results->firstFailLine;
    while (v > 0) {
        digits[d++] = (char_t)('0' + (v % 10));
        v /= 10;
    }
    while (d > 0) {
        buffer[n++] = digits[--d];
    }
    buffer[n] = 0;
    return n;
}
