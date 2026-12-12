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

void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Copy(IEcoMemoryAllocator1Ptr_t me, voidptr_t pvDst, voidptr_t pvSrc, uint32_t size);
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_RetrieveSize(IEcoMemoryAllocator1Ptr_t me, voidptr_t pv);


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
int16_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_QueryInterface(IEcoMemoryAllocator1Ptr_t me, const UGUID* riid, voidptr_t* ppv) {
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

#define TAG       sizeof(CEcoMemoryBlockTag)
#define MIN_BLOCK sizeof(CEcoMemoryFreeTag)
#define MIN_SPLIT (sizeof(CEcoMemoryFreeTag) + 8)

typedef CEcoMemoryManager1Lab_623E1838 Heap;
typedef CEcoMemoryBlockTag Block;
typedef CEcoMemoryFreeTag FreeBlock;

static uint64_t BlockSize(Heap* h, Block* b) {
    return (b->next ? (uint64_t)b->next : (uint64_t)h->m_pHeapEnd) - (uint64_t)b;
}

static void FreeListLink(Heap* h, FreeBlock* prev, FreeBlock* next, FreeBlock* mid) {
    if (mid) { mid->freeprevious = (Block*)prev; mid->freenext = (Block*)next; }
    if (prev) prev->freenext = (Block*)(mid ? mid : next); else h->m_pFreeList = mid ? mid : next;
    if (next) next->freeprevious = (Block*)(mid ? mid : prev);
}

static void FreeListRemove(Heap* h, FreeBlock* b) {
    FreeListLink(h, (FreeBlock*)b->freeprevious, (FreeBlock*)b->freenext, 0);
}

static Block* FindUsedBlock(Heap* h, voidptr_t pv) {
    uint64_t a = (uint64_t)pv;
    if ((a & 7) || a < (uint64_t)h->m_pHeapStart + TAG || a >= (uint64_t)h->m_pHeapEnd) return 0;
    return ((Block*)(a - TAG))->status == ECO_MEMORY_BLOCK_USED ? (Block*)(a - TAG) : 0;
}

static void Release(Heap* h, Block* b) {
    Block* left = b->previous;
    Block* right = b->next;
    if (right && right->status == ECO_MEMORY_BLOCK_FREE) {
        FreeListRemove(h, (FreeBlock*)right);
        b->next = right->next;
        if (right->next) right->next->previous = b;
    }
    if (left && left->status == ECO_MEMORY_BLOCK_FREE) {
        left->next = b->next;
        if (b->next) b->next->previous = left;
        return;
    }
    b->status = ECO_MEMORY_BLOCK_FREE;
    FreeListLink(h, 0, h->m_pFreeList, (FreeBlock*)b);
}

static void Split(Heap* h, Block* b, uint64_t need, FreeBlock* prev, FreeBlock* next) {
    FreeBlock* rest = 0;
    if (BlockSize(h, b) - need >= MIN_SPLIT) {
        rest = (FreeBlock*)((uint64_t)b + need);
        rest->previous = b;
        rest->next = b->next;
        rest->status = ECO_MEMORY_BLOCK_FREE;
        if (b->next) b->next->previous = (Block*)rest;
        b->next = (Block*)rest;
    }
    FreeListLink(h, prev, next, rest);
}

/*
 *
 * <сводка>
 *   Функция Alloc
 * </сводка>
 *
 * <описание>
 *   Первый подходящий свободный блок (first fit); лишнее отрезается.
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Alloc(IEcoMemoryAllocator1Ptr_t me, uint32_t size) {
    Heap* h = (Heap*)((uint64_t)me - sizeof(voidptr_t));
    uint64_t need = (((uint64_t)size + 7) & ~7ULL) + TAG;
    FreeBlock* b;
    if (size == 0) return 0;
    if (need < MIN_BLOCK) need = MIN_BLOCK;
    for (b = h->m_pFreeList; b; b = (FreeBlock*)b->freenext) {
        if (BlockSize(h, (Block*)b) < need) continue;
        b->status = ECO_MEMORY_BLOCK_USED;
        Split(h, (Block*)b, need, (FreeBlock*)b->freeprevious, (FreeBlock*)b->freenext);
        h->m_iBlockNum++;
        h->m_iAllocSize += (uint32_t)(BlockSize(h, (Block*)b) - TAG);
        return (char*)b + TAG;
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
 *   Освобождает блок и сливает его со свободными соседями.
 * </описание>
 *
 */
void ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Free(IEcoMemoryAllocator1Ptr_t me, voidptr_t pv) {
    Heap* h = (Heap*)((uint64_t)me - sizeof(voidptr_t));
    Block* b = FindUsedBlock(h, pv);
    if (!b) return;
    h->m_iBlockNum--;
    h->m_iAllocSize -= (uint32_t)(BlockSize(h, b) - TAG);
    Release(h, b);
}

/*
 *
 * <сводка>
 *   Функция Realloc
 * </сводка>
 *
 * <описание>
 *   Меняет размер блока: расширяется за счёт свободного соседа справа,
 *   а если не выходит - переносит данные в новый блок.
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Realloc(IEcoMemoryAllocator1Ptr_t me, voidptr_t pv, uint32_t size) {
    Heap* h = (Heap*)((uint64_t)me - sizeof(voidptr_t));
    Block* b;
    Block* right;
    FreeBlock* prev;
    FreeBlock* next;
    uint64_t need = (((uint64_t)size + 7) & ~7ULL) + TAG;
    void* p;
    if (pv == 0) return CEcoMemoryAllocator1Lab_623E1838_Alloc(me, size);
    if (size == 0) { CEcoMemoryAllocator1Lab_623E1838_Free(me, pv); return 0; }
    b = FindUsedBlock(h, pv);
    if (!b) return 0;
    if (need <= BlockSize(h, b)) return pv;
    right = b->next;
    if (right && right->status == ECO_MEMORY_BLOCK_FREE && BlockSize(h, b) + BlockSize(h, right) >= need) {
        h->m_iAllocSize -= (uint32_t)(BlockSize(h, b) - TAG);
        prev = (FreeBlock*)((FreeBlock*)right)->freeprevious;
        next = (FreeBlock*)((FreeBlock*)right)->freenext;
        b->next = right->next;
        if (right->next) right->next->previous = b;
        Split(h, b, need, prev, next);
        h->m_iAllocSize += (uint32_t)(BlockSize(h, b) - TAG);
        return pv;
    }
    p = CEcoMemoryAllocator1Lab_623E1838_Alloc(me, size);
    if (p) {
        CEcoMemoryAllocator1Lab_623E1838_Copy(me, p, pv, (uint32_t)(BlockSize(h, b) - TAG));
        CEcoMemoryAllocator1Lab_623E1838_Free(me, pv);
    }
    return p;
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
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Copy(IEcoMemoryAllocator1Ptr_t me, voidptr_t pvDst, voidptr_t pvSrc, uint32_t size) {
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
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Fill(IEcoMemoryAllocator1Ptr_t me, voidptr_t pvDst, char_t Fill, uint32_t size) {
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
int16_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Compare(IEcoMemoryAllocator1Ptr_t me, voidptr_t pv1, voidptr_t pv2, uint32_t size) {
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


/*
 *
 * <сводка>
 *   Функция RetrieveSize
 * </сводка>
 *
 * <описание>
 *   Размер пользовательской области блока (0 - указатель неверный).
 * </описание>
 *
 */
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_RetrieveSize(IEcoMemoryAllocator1Ptr_t me, voidptr_t pv) {
    Heap* h = (Heap*)((uint64_t)me - sizeof(voidptr_t));
    Block* b = FindUsedBlock(h, pv);

    return b ? (uint32_t)(BlockSize(h, b) - TAG) : 0;
}
