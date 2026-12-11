/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   IEcoMemoryAllocator1
 * </сводка>
 *
 * <описание>
 *   Данный исходный код описывает реализацию интерфейсов IEcoMemoryAllocator1
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2016 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */

#include "IEcoSystem1.h"
#include "CEcoMemoryManager1Lab.h"

void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Copy(
    IEcoMemoryAllocator1Ptr_t me, voidptr_t pvDst, voidptr_t pvSrc, uint32_t size);

uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_RetrieveSize(
    IEcoMemoryAllocator1Ptr_t me, voidptr_t pv);


/*
 *
 * <сводка>
 *   Функция QueryInterface
 * </сводка>
 *
 * <описание>
 *   Функция QueryInterface для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
int16_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_QueryInterface(
    IEcoMemoryAllocator1Ptr_t me, const UGUID* riid, voidptr_t* ppv) {
    CEcoMemoryManager1Lab_623E1838* pCMe;
    if (me == 0 || riid == 0 || ppv == 0)
        return ERR_ECO_POINTER;
    pCMe = (CEcoMemoryManager1Lab_623E1838*)
        ((uint64_t)me - sizeof(voidptr_t));
    if (IsEqualUGUID(riid, &IID_IEcoMemoryManager1)) {
        *ppv = &pCMe->m_pVTblIMgr;
    }
    else if (IsEqualUGUID(riid, &IID_IEcoMemoryAllocator1)) {
        *ppv = &pCMe->m_pVTblIMem;
    }
    else if (IsEqualUGUID(riid, &IID_IEcoVirtualMemory1)) {
        *ppv = &pCMe->m_pVTblIVirtual;
    }
    else if (IsEqualUGUID(riid, &IID_IEcoUnknown)) {
        *ppv = &pCMe->m_pVTblIMgr;
    }
    else {
        *ppv = 0;
        return ERR_ECO_NOINTERFACE;
    }
    pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    return ERR_ECO_SUCCESS;
}

/*
 *
 * <сводка>
 *   Функция AddRef
 * </сводка>
 *
 * <описание>
 *   Функция AddRef для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_AddRef(IEcoMemoryAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe;
    if (me == 0) return 0;
    pCMe = (CEcoMemoryManager1Lab_623E1838*)
        ((uint64_t)me - sizeof(voidptr_t));
    return atomicincrement_int32_t(&pCMe->m_cRef);
}

/*
 *
 * <сводка>
 *   Функция Release
 * </сводка>
 *
 * <описание>
 *   Функция Release для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Release(IEcoMemoryAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe;
    uint32_t refCount;
    if (me == 0) return 0;
    pCMe = (CEcoMemoryManager1Lab_623E1838*)
        ((uint64_t)me - sizeof(voidptr_t));
    refCount = atomicdecrement_int32_t(&pCMe->m_cRef);
    if (refCount == 0) {
        deleteCEcoMemoryManager1Lab_623E1838((IEcoMemoryManager1*)pCMe);
        return 0;
    }
    return refCount;
}

/*
 *
 * <сводка>
 *   Функция Alloc
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */


void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Alloc(IEcoMemoryAllocator1Ptr_t me, uint32_t size) {
    CEcoMemoryManager1Lab_623E1838* pCMe;
    CEcoMemoryFreeTag* freeBlock;
    CEcoMemoryFreeTag* newFreeBlock;
    CEcoMemoryFreeTag* nextFree;
    CEcoMemoryFreeTag* previousFree;
    CEcoMemoryBlockRef physicalNext;
    uint64_t blockAddress;
    uint64_t blockSize;
    uint64_t alignedSize;
    uint64_t requiredSize;
    uint64_t remainder;
    if (me == 0 || size == 0)
        return 0;
    pCMe = (CEcoMemoryManager1Lab_623E1838*)
        ((uint64_t)me - sizeof(voidptr_t));
    if (pCMe->m_pFreeList == 0 || pCMe->m_pHeapEnd == 0)
        return 0;
    alignedSize = ((uint64_t)size + 7U) & ~((uint64_t)7U);
    if (alignedSize < size)
        return 0;
    requiredSize = sizeof(CEcoMemoryBlockTag) + alignedSize;
    if (requiredSize < sizeof(CEcoMemoryFreeTag))
        requiredSize = sizeof(CEcoMemoryFreeTag);
    freeBlock = pCMe->m_pFreeList;
    while (freeBlock != 0) {
        blockAddress = (uint64_t)freeBlock;
        if (blockAddress < (uint64_t)pCMe->m_pHeapStart ||
            blockAddress >= (uint64_t)pCMe->m_pHeapEnd)
            return 0;
        physicalNext = freeBlock->next;
        if (physicalNext != 0) {
            if ((uint64_t)physicalNext <= blockAddress ||
                (uint64_t)physicalNext > (uint64_t)pCMe->m_pHeapEnd)
                return 0;
            blockSize = (uint64_t)physicalNext - blockAddress;
        }
        else {
            blockSize = (uint64_t)pCMe->m_pHeapEnd - blockAddress;
        }
        if (blockSize < sizeof(CEcoMemoryFreeTag))
            return 0;
        nextFree = (CEcoMemoryFreeTag*)freeBlock->freenext;
        previousFree = (CEcoMemoryFreeTag*)freeBlock->freeprevious;
        if (freeBlock->status != ECO_MEMORY_BLOCK_FREE)
            return 0;
        if (blockSize >= requiredSize) {
            remainder = blockSize - requiredSize;
            if (remainder >= sizeof(CEcoMemoryFreeTag) + 8U) {
                newFreeBlock = (CEcoMemoryFreeTag*)
                    (blockAddress + requiredSize);
                newFreeBlock->previous = (CEcoMemoryBlockRef)freeBlock;
                newFreeBlock->next = physicalNext;
                newFreeBlock->status = ECO_MEMORY_BLOCK_FREE;
                newFreeBlock->freeprevious = (CEcoMemoryBlockRef)previousFree;
                newFreeBlock->freenext = (CEcoMemoryBlockRef)nextFree;
                if (physicalNext != 0)
                    physicalNext->previous = (CEcoMemoryBlockRef)newFreeBlock;
                freeBlock->next = (CEcoMemoryBlockRef)newFreeBlock;
                if (previousFree != 0)
                    previousFree->freenext = (CEcoMemoryBlockRef)newFreeBlock;
                else
                    pCMe->m_pFreeList = newFreeBlock;
                if (nextFree != 0)
                    nextFree->freeprevious = (CEcoMemoryBlockRef)newFreeBlock;
                freeBlock->status = ECO_MEMORY_BLOCK_USED;
                pCMe->m_iAllocSize += (uint32_t)(requiredSize - sizeof(CEcoMemoryBlockTag));
            }
            else {
                if (previousFree != 0)
                    previousFree->freenext = (CEcoMemoryBlockRef)nextFree;
                else
                    pCMe->m_pFreeList = nextFree;
                if (nextFree != 0)
                    nextFree->freeprevious = (CEcoMemoryBlockRef)previousFree;
                freeBlock->status = ECO_MEMORY_BLOCK_USED;
                pCMe->m_iAllocSize += (uint32_t)(blockSize - sizeof(CEcoMemoryBlockTag));
            }
            pCMe->m_iBlockNum++;
            return (void*)(blockAddress + sizeof(CEcoMemoryBlockTag));
        }
        freeBlock = nextFree;
    }
    return 0;
}



/*
 *
 * <сводка>
 *   Функция Free
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */

void ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Free(IEcoMemoryAllocator1Ptr_t me, voidptr_t pv) {
    CEcoMemoryManager1Lab_623E1838* pCMe;
    CEcoMemoryBlockTag* block;
    CEcoMemoryBlockTag* previousBlock;
    CEcoMemoryBlockTag* nextBlock;
    CEcoMemoryFreeTag* freeBlock;
    CEcoMemoryFreeTag* freePrevious;
    CEcoMemoryFreeTag* freeNext;
    uint64_t address;
    uint64_t blockAddress;
    uint64_t blockSize;
    if (me == 0 || pv == 0)
        return;
    pCMe = (CEcoMemoryManager1Lab_623E1838*)
        ((uint64_t)me - sizeof(voidptr_t));
    address = (uint64_t)pv;
    if (pCMe->m_pHeapStart == 0 ||
        pCMe->m_pHeapEnd == 0 ||
        address < (uint64_t)pCMe->m_pHeapStart + sizeof(CEcoMemoryBlockTag) ||
        address >= (uint64_t)pCMe->m_pHeapEnd)
        return;
    
    /* Указатели, выданные Alloc, всегда кратны 8 */
    if ((address & 7U) != 0)
        return;
    blockAddress = address - sizeof(CEcoMemoryBlockTag);
    block = (CEcoMemoryBlockTag*)blockAddress;
    if (blockAddress < (uint64_t)pCMe->m_pHeapStart ||
        blockAddress >= (uint64_t)pCMe->m_pHeapEnd ||
        block->status != ECO_MEMORY_BLOCK_USED)
        return;
    previousBlock = block->previous;
    nextBlock = block->next;
    /* previous должен лежать внутри кучи до текущего блока и указывать на него обратно */
    if (previousBlock != 0) {
        uint64_t previousAddress = (uint64_t)previousBlock;
        if (previousAddress < (uint64_t)pCMe->m_pHeapStart ||
            previousAddress >= blockAddress ||
            (previousAddress & 7U) != 0 ||
            previousAddress + sizeof(CEcoMemoryBlockTag) > blockAddress)
            return;
        if (previousBlock->next != block)
            return;
    }
    if (nextBlock != 0 &&
        ((uint64_t)nextBlock <= blockAddress ||
         (uint64_t)nextBlock >= (uint64_t)pCMe->m_pHeapEnd ||
         nextBlock->previous != block))
        return;
    if (nextBlock != 0)
        blockSize = (uint64_t)nextBlock - blockAddress;
    else
        blockSize = (uint64_t)pCMe->m_pHeapEnd - blockAddress;
    if (blockSize < sizeof(CEcoMemoryFreeTag))
        return;
    if (pCMe->m_iAllocSize >= blockSize - sizeof(CEcoMemoryBlockTag))
        pCMe->m_iAllocSize -= (uint32_t)(blockSize - sizeof(CEcoMemoryBlockTag));
    else
        pCMe->m_iAllocSize = 0;
    if (pCMe->m_iBlockNum > 0)
        pCMe->m_iBlockNum--;
    /* Добавляем блок в начало списка свободных */
    freeBlock = (CEcoMemoryFreeTag*)block;
    freeBlock->status = ECO_MEMORY_BLOCK_FREE;
    freeBlock->freeprevious = 0;
    freeBlock->freenext = (CEcoMemoryBlockRef)pCMe->m_pFreeList;
    if (pCMe->m_pFreeList != 0)
        pCMe->m_pFreeList->freeprevious = (CEcoMemoryBlockRef)freeBlock;
    pCMe->m_pFreeList = freeBlock;
    /* Слияние с предыдущим физическим блоком */
    if (previousBlock != 0 &&
        previousBlock->status == ECO_MEMORY_BLOCK_FREE) {
        /* Удаляем текущий блок из списка свободных */
        freeNext = (CEcoMemoryFreeTag*)freeBlock->freenext;
        if (freeNext != 0)
            freeNext->freeprevious = 0;
        pCMe->m_pFreeList = freeNext;
        /* Объединяем физические блоки */
        previousBlock->next = block->next;
        if (nextBlock != 0)
            nextBlock->previous = previousBlock;
        freeBlock = (CEcoMemoryFreeTag*)previousBlock;
        block = previousBlock;
    }
    /* Слияние со следующим физическим блоком */
    nextBlock = block->next;
    if (nextBlock != 0 && nextBlock->status == ECO_MEMORY_BLOCK_FREE) {
        CEcoMemoryFreeTag* nextFree = (CEcoMemoryFreeTag*)nextBlock;
        freePrevious = (CEcoMemoryFreeTag*)nextFree->freeprevious;
        freeNext = (CEcoMemoryFreeTag*)nextFree->freenext;
        /* Удаляем следующий блок из списка свободных */
        if (freePrevious != 0)
            freePrevious->freenext = (CEcoMemoryBlockRef)freeNext;
        else
            pCMe->m_pFreeList = freeNext;
        if (freeNext != 0)
            freeNext->freeprevious = (CEcoMemoryBlockRef)freePrevious;
        /* Объединяем физические блоки */
        freeBlock->next = nextFree->next;
        if (nextFree->next != 0)
            nextFree->next->previous = (CEcoMemoryBlockRef)freeBlock;
    }
}


/*
 *
 * <сводка>
 *   Функция Realloc
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */

void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Realloc(IEcoMemoryAllocator1Ptr_t me, voidptr_t pv, uint32_t size) {
    void* newPointer;
    uint32_t oldSize;
    uint32_t copySize;
    uint64_t alignedSize;
    uint64_t requiredSize;
    uint64_t blockAddress;
    uint64_t combinedSize;
    uint64_t remainder;
    uint64_t afterNextAddress;
    CEcoMemoryManager1Lab_623E1838* pCMe;
    CEcoMemoryBlockTag* block;
    CEcoMemoryBlockTag* nextBlock;
    CEcoMemoryBlockRef afterNext;
    CEcoMemoryFreeTag* freePrevious;
    CEcoMemoryFreeTag* freeNext;
    CEcoMemoryFreeTag* newFreeBlock;
    if (me == 0)
        return 0;
    if (pv == 0)
        return CEcoMemoryAllocator1Lab_623E1838_Alloc(me, size);
    if (size == 0) {
        CEcoMemoryAllocator1Lab_623E1838_Free(me, pv);
        return 0;
    }
    pCMe = (CEcoMemoryManager1Lab_623E1838*)
        ((uint64_t)me - sizeof(voidptr_t));
    oldSize = CEcoMemoryAllocator1Lab_623E1838_RetrieveSize(me, pv);
    if (oldSize == 0)
        return 0;
    alignedSize = ((uint64_t)size + 7U) & ~((uint64_t)7U);
    if (alignedSize < size || alignedSize > 0xFFFFFFFFULL)
        return 0;
    if (alignedSize <= oldSize)
        return pv;
    blockAddress = (uint64_t)pv - sizeof(CEcoMemoryBlockTag);
    block = (CEcoMemoryBlockTag*)blockAddress;
    requiredSize = sizeof(CEcoMemoryBlockTag) + alignedSize;
    if (requiredSize < sizeof(CEcoMemoryFreeTag))
        requiredSize = sizeof(CEcoMemoryFreeTag);
    /* Проверяем следующий физический блок */
    nextBlock = block->next;
    if (nextBlock == 0 ||
        (uint64_t)nextBlock <= blockAddress ||
        (uint64_t)nextBlock >= (uint64_t)pCMe->m_pHeapEnd ||
        nextBlock->previous != block ||
        nextBlock->status != ECO_MEMORY_BLOCK_FREE)
        goto move_block;
    afterNext = nextBlock->next;
    if (afterNext != 0) {
        afterNextAddress = (uint64_t)afterNext;
        if (afterNextAddress <= (uint64_t)nextBlock ||
            afterNextAddress > (uint64_t)pCMe->m_pHeapEnd ||
            afterNext->previous != nextBlock)
            goto move_block;
        combinedSize = afterNextAddress - blockAddress;
    }
    else {
        combinedSize = (uint64_t)pCMe->m_pHeapEnd - blockAddress;
    }
    if (combinedSize < requiredSize)
        goto move_block;
    /* Сохраняем соседей следующего блока в списке свободных */
    freePrevious = (CEcoMemoryFreeTag*)
        ((CEcoMemoryFreeTag*)nextBlock)->freeprevious;
    freeNext = (CEcoMemoryFreeTag*)
        ((CEcoMemoryFreeTag*)nextBlock)->freenext;
    /* Удаляем следующий блок из списка свободных */
    if (freePrevious != 0)
        freePrevious->freenext = (CEcoMemoryBlockRef)freeNext;
    else
        pCMe->m_pFreeList = freeNext;
    if (freeNext != 0)
        freeNext->freeprevious = (CEcoMemoryBlockRef)freePrevious;
    remainder = combinedSize - requiredSize;
    /* Создаём остаточный свободный блок */
    if (remainder >= sizeof(CEcoMemoryFreeTag) + 8U) {
        newFreeBlock = (CEcoMemoryFreeTag*)
            (blockAddress + requiredSize);
        newFreeBlock->previous = (CEcoMemoryBlockRef)block;
        newFreeBlock->next = afterNext;
        newFreeBlock->status = ECO_MEMORY_BLOCK_FREE;
        newFreeBlock->freeprevious = (CEcoMemoryBlockRef)freePrevious;
        newFreeBlock->freenext = (CEcoMemoryBlockRef)freeNext;
        if (afterNext != 0)
            afterNext->previous = (CEcoMemoryBlockRef)newFreeBlock;
        block->next = (CEcoMemoryBlockRef)newFreeBlock;
        if (freePrevious != 0)
            freePrevious->freenext = (CEcoMemoryBlockRef)newFreeBlock;
        else
            pCMe->m_pFreeList = newFreeBlock;
        if (freeNext != 0)
            freeNext->freeprevious = (CEcoMemoryBlockRef)newFreeBlock;
        pCMe->m_iAllocSize += (uint32_t)(requiredSize - sizeof(CEcoMemoryBlockTag) - oldSize);
    }
    else {
        /* Используем объединённую область целиком */
        block->next = afterNext;
        if (afterNext != 0)
            afterNext->previous = (CEcoMemoryBlockRef)block;
        pCMe->m_iAllocSize += (uint32_t)(combinedSize - sizeof(CEcoMemoryBlockTag) - oldSize);
    }
    return pv;

move_block:
    newPointer = CEcoMemoryAllocator1Lab_623E1838_Alloc(me, size);
    if (newPointer == 0)
        return 0;
    copySize = oldSize < size ? oldSize : size;
    CEcoMemoryAllocator1Lab_623E1838_Copy(me, newPointer, pv, copySize);
    CEcoMemoryAllocator1Lab_623E1838_Free(me, pv);
    return newPointer;
}


/*
 *
 * <сводка>
 *   Функция Copy
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Copy(
    IEcoMemoryAllocator1Ptr_t me, voidptr_t pvDst,
    voidptr_t pvSrc, uint32_t size) {
    uint8_t* dst = (uint8_t*)pvDst;
    uint8_t* src = (uint8_t*)pvSrc;
    uint32_t i;
    if (me == 0 || pvDst == 0 || pvSrc == 0) return 0;
    if (dst == src || size == 0) return pvDst;
    if ((uint64_t)dst < (uint64_t)src || (uint64_t)dst >= (uint64_t)src + size) {
        for (i = 0; i < size; i++)
            dst[i] = src[i];
    }
    else {
        for (i = size; i > 0; i--)
            dst[i - 1] = src[i - 1];
    }
    return pvDst;
}

/*
 *
 * <сводка>
 *   Функция Fill
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Fill(
    IEcoMemoryAllocator1Ptr_t me, voidptr_t pvDst,
    char_t Fill, uint32_t size) {
    uint8_t* dst = (uint8_t*)pvDst;
    uint32_t i;
    if (me == 0 || pvDst == 0) return 0;
    for (i = 0; i < size; i++)
        dst[i] = (uint8_t)Fill;
    return pvDst;
}

/*
 *
 * <сводка>
 *   Функция Compare
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
int16_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Compare(
    IEcoMemoryAllocator1Ptr_t me, voidptr_t pv1,
    voidptr_t pv2, uint32_t size) {
    uint8_t* p1 = (uint8_t*)pv1;
    uint8_t* p2 = (uint8_t*)pv2;
    uint32_t i;
    if (me == 0 || pv1 == 0 || pv2 == 0) return -1;
    for (i = 0; i < size; i++) {
        if (p1[i] < p2[i]) return -1;
        if (p1[i] > p2[i]) return 1;
    }
    return 0;
}


uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_RetrieveSize(IEcoMemoryAllocator1Ptr_t me, voidptr_t pv) {
    CEcoMemoryManager1Lab_623E1838* pCMe;
    CEcoMemoryBlockTag* block;
    CEcoMemoryBlockRef nextBlock;
    uint64_t address;
    uint64_t blockAddress;
    uint64_t blockEnd;
    uint64_t blockSize;
    if (me == 0 || pv == 0)
        return 0;
    pCMe = (CEcoMemoryManager1Lab_623E1838*)
        ((uint64_t)me - sizeof(voidptr_t));
    if (pCMe->m_pHeapStart == 0 || pCMe->m_pHeapEnd == 0)
        return 0;
    address = (uint64_t)pv;
    if (address < (uint64_t)pCMe->m_pHeapStart + sizeof(CEcoMemoryBlockTag) || address >= (uint64_t)pCMe->m_pHeapEnd)
        return 0;
    blockAddress = address - sizeof(CEcoMemoryBlockTag);
    block = (CEcoMemoryBlockTag*)blockAddress;
    if (blockAddress < (uint64_t)pCMe->m_pHeapStart || blockAddress >= (uint64_t)pCMe->m_pHeapEnd)
        return 0;
    if (block->status != ECO_MEMORY_BLOCK_USED)
        return 0;
    nextBlock = block->next;
    if (nextBlock != 0) {
        blockEnd = (uint64_t)nextBlock;
        if (blockEnd <= blockAddress || blockEnd > (uint64_t)pCMe->m_pHeapEnd || nextBlock->previous != block)
            return 0;
    }
    else {
        blockEnd = (uint64_t)pCMe->m_pHeapEnd;
    }
    if (blockEnd <= address)
        return 0;
    blockSize = blockEnd - blockAddress;
    if (blockSize < sizeof(CEcoMemoryBlockTag))
        return 0;
    if (blockSize - sizeof(CEcoMemoryBlockTag) > 0xFFFFFFFFULL)
        return 0;
    return (uint32_t)(
        blockSize - sizeof(CEcoMemoryBlockTag)
    );
}
