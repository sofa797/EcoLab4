/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   CEcoMemoryManager1Lab_623E1838
 * </сводка>
 *
 * <описание>
 *   Данный исходный код описывает реализацию интерфейсов CEcoMemoryManager1Lab_623E1838
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2018 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */

#include "IEcoSystem1.h"
#include "IEcoInterfaceBus1.h"
#include "IdEcoInterfaceBus1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "CEcoMemoryManager1Lab.h"
#include "CEcoMemoryAllocator1Lab.h"
#include "CEcoVirtualMemory1Lab.h"

#define ECO_MEMORY_ALIGNMENT 8U
#define ECO_ALIGN_UP(value) (((value) + ECO_MEMORY_ALIGNMENT - 1U) & ~((uint64_t)ECO_MEMORY_ALIGNMENT - 1U))
CEcoMemoryManager1Lab_623E1838 g_xCEcoMemoryManager1Lab_623E1838 = {0};

/*
 *
 * <сводка>
 *   Функция QueryInterface
 * </сводка>
 *
 * <описание>
 *   Функция QueryInterface для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static int16_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_QueryInterface(/* in */ IEcoMemoryManager1Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    if ( IsEqualUGUID(riid, &IID_IEcoMemoryManager1) ) {
        *ppv = &pCMe->m_pVTblIMgr;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoMemoryAllocator1) ) {
        *ppv = &pCMe->m_pVTblIMem;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoVirtualMemory1) ) {
        *ppv = &pCMe->m_pVTblIVirtual;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoUnknown) ) {
        *ppv = &pCMe->m_pVTblIMgr;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else {
        *ppv = 0;
        return ERR_ECO_NOINTERFACE;
    }
    return ERR_ECO_SUCCESS;
}

/*
 *
 * <сводка>
 *   Функция AddRef
 * </сводка>
 *
 * <описание>
 *   Функция AddRef для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static uint32_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_AddRef(/* in */ IEcoMemoryManager1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    if (me == 0 ) {
        return -1;
    }
    return atomicincrement_int32_t(&pCMe->m_cRef);
}

/*
 *
 * <сводка>
 *   Функция Release
 * </сводка>
 *
 * <описание>
 *   Функция Release для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static uint32_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_Release(/* in */ IEcoMemoryManager1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    if (me == 0 ) {
        return -1;
    }
    atomicdecrement_int32_t(&pCMe->m_cRef);
    if ( pCMe->m_cRef == 0 ) {
        deleteCEcoMemoryManager1Lab_623E1838((IEcoMemoryManager1*)pCMe);
        return 0;
    }
    return pCMe->m_cRef;
}

/*
 *
 * <сводка>
 *   Функция Init
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */

static int16_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_Init(IEcoMemoryManager1Ptr_t me, voidptr_t startAddress, uint32_t size) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    uint64_t start;
    uint64_t end;
    uint64_t alignedStart;
    uint64_t alignedEnd;
    uint32_t usableSize;
    CEcoMemoryFreeTag* firstBlock;
    if (me == 0 || startAddress == 0 || size == 0) {
        return -1;
    }
    start = (uint64_t)startAddress;
    end = start + size;
    if (end < start) {
        return -1;
    }
    alignedStart = ECO_ALIGN_UP(start);
    alignedEnd = end & ~((uint64_t)ECO_MEMORY_ALIGNMENT - 1U);
    if (alignedEnd <= alignedStart) {
        return -1;
    }
    usableSize = (uint32_t)(alignedEnd - alignedStart);
    if (usableSize < ECO_ALIGN_UP(sizeof(CEcoMemoryFreeTag) + 8U)) {
        return -1;
    }

    firstBlock = (CEcoMemoryFreeTag*)alignedStart;
    firstBlock->previous = 0;
    firstBlock->next = 0;
    firstBlock->status = ECO_MEMORY_BLOCK_FREE;
    firstBlock->freeprevious = 0;
    firstBlock->freenext = 0;

    pCMe->m_pHeapStart = (char_t*)alignedStart;
    pCMe->m_pHeapBreak = (char_t*)alignedEnd;
    pCMe->m_pHeapEnd = (char_t*)alignedEnd;
    /* Начальное состояние менеджера */
    pCMe->m_iHeapSize = usableSize;
    pCMe->m_iAllocSize = 0;
    pCMe->m_iBlockNum = 0;
    pCMe->m_pFreeList = firstBlock;
    return 0;
}

static uint64_t BlockSize(CEcoMemoryManager1Lab_623E1838* pCMe, CEcoMemoryBlockTag* block) {
    return (block->next ? (uint64_t)block->next : (uint64_t)pCMe->m_pHeapEnd) - (uint64_t)block;
}

/*
 *
 * <сводка>
 *   Функция get_Status
 * </сводка>
 *
 * <описание>
 *   Обходит все блоки кучи и считает свободный объём.
 * </описание>
 *
 */
static bool_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_get_Status(IEcoMemoryManager1Ptr_t me, ECOMEMORYMANAGER1STATUS* status) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    CEcoMemoryBlockTag* block;
    uint32_t freeSize = 0;
    if (status == 0 || pCMe->m_pHeapStart == 0) return 0;
    for (block = (CEcoMemoryBlockTag*)pCMe->m_pHeapStart; block; block = block->next) {
        if (block->status == ECO_MEMORY_BLOCK_FREE)
            freeSize += (uint32_t)(BlockSize(pCMe, block) - sizeof(CEcoMemoryBlockTag));
    }
    status->lowAddr = (uint32_t)(uint64_t)pCMe->m_pHeapStart;
    status->highAddr = (uint32_t)((uint64_t)pCMe->m_pHeapStart >> 32);
    status->totalSize = pCMe->m_iHeapSize;
    status->freeSize = freeSize;
    status->usedBlocks = pCMe->m_iBlockNum;
    return 1;
}

/*
 *
 * <сводка>
 *   Функция get_UsedBlocks
 * </сводка>
 *
 * <описание>
 *   Записывает занятые блоки в массив blocks (на входе *sizeInBlocks - его
 *   вместимость, на выходе - число занятых блоков).
 * </описание>
 *
 */
static bool_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_get_UsedBlocks(IEcoMemoryManager1Ptr_t me, ECOMEMORYMANAGER1BLOCK* blocks, uint32_t* sizeInBlocks) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    CEcoMemoryBlockTag* block;
    uint32_t capacity;
    uint32_t count = 0;
    uint64_t data;
    if (sizeInBlocks == 0 || pCMe->m_pHeapStart == 0) return 0;
    capacity = *sizeInBlocks;
    for (block = (CEcoMemoryBlockTag*)pCMe->m_pHeapStart; block; block = block->next) {
        if (block->status != ECO_MEMORY_BLOCK_USED) continue;
        if (blocks && count < capacity) {
            data = (uint64_t)block + sizeof(CEcoMemoryBlockTag);
            blocks[count].lowAddr = (uint32_t)data;
            blocks[count].highAddr = (uint32_t)(data >> 32);
            blocks[count].size = (uint32_t)(BlockSize(pCMe, block) - sizeof(CEcoMemoryBlockTag));
        }
        count++;
    }
    *sizeInBlocks = count;
    return (blocks == 0 || capacity >= count) ? 1 : 0;
}


/*
 *
 * <сводка>
 *   Функция Init
 * </сводка>
 *
 * <описание>
 *   Функция инициализации экземпляра
 * </описание>
 *
 */
int16_t ECOCALLMETHOD initCEcoMemoryManager1Lab_623E1838(/*in*/ IEcoMemoryManager1Ptr_t me, /* in */ IEcoUnknownPtr_t pIUnkSystem) {
    if (me == 0 ) {
        return -1;
    }
    return 0;
}

IEcoMemoryManager1VTbl g_x00000000000000000000B00000000101VTbl_623E1838 = {
    CEcoMemoryManager1Lab_623E1838_QueryInterface,
    CEcoMemoryManager1Lab_623E1838_AddRef,
    CEcoMemoryManager1Lab_623E1838_Release,
    CEcoMemoryManager1Lab_623E1838_Init,
    CEcoMemoryManager1Lab_623E1838_get_Status,
    CEcoMemoryManager1Lab_623E1838_get_UsedBlocks
};

IEcoMemoryAllocator1VTbl g_x00000000000000000000B00000000102VTbl_623E1838 = {
    CEcoMemoryAllocator1Lab_623E1838_QueryInterface,
    CEcoMemoryAllocator1Lab_623E1838_AddRef,
    CEcoMemoryAllocator1Lab_623E1838_Release,
    CEcoMemoryAllocator1Lab_623E1838_Alloc,
    CEcoMemoryAllocator1Lab_623E1838_Free,
    CEcoMemoryAllocator1Lab_623E1838_Realloc,
    CEcoMemoryAllocator1Lab_623E1838_Copy,
    CEcoMemoryAllocator1Lab_623E1838_Fill,
    CEcoMemoryAllocator1Lab_623E1838_Compare,
    CEcoMemoryAllocator1Lab_623E1838_RetrieveSize
};

IEcoVirtualMemory1VTbl g_x00000000000000000000B00000000103VTbl_623E1838 = {
    CEcoVirtualMemory1Lab_623E1838_QueryInterface,
    CEcoVirtualMemory1Lab_623E1838_AddRef,
    CEcoVirtualMemory1Lab_623E1838_Release,
    CEcoVirtualMemory1Lab_623E1838_Init,
    CEcoVirtualMemory1Lab_623E1838_Alloc,
    CEcoVirtualMemory1Lab_623E1838_Free
};

/*
 *
 * <сводка>
 *   Функция Create
 * </сводка>
 *
 * <описание>
 *   Функция создания экземпляра
 * </описание>
 *
 */
int16_t ECOCALLMETHOD createCEcoMemoryManager1Lab_623E1838(/* in */ IEcoUnknownPtr_t pIUnkSystem, /* in */ IEcoUnknownPtr_t pIUnkOuter, /* out */ IEcoMemoryManager1Ptr_t* ppIMemMgr) {
    CEcoMemoryManager1Lab_623E1838* pCMe = 0;
    int16_t result = -1;
    IEcoInterfaceBus1* pIBus = 0;
    if (ppIMemMgr == 0) {
        return result;
    }
    pCMe = &g_xCEcoMemoryManager1Lab_623E1838;
    if (pCMe->m_cRef == 0 ) {
        pCMe->m_cRef = 1;
        pCMe->m_pISys = (IEcoSystem1*)pIUnkSystem;
        pCMe->m_pVTblIMgr = &g_x00000000000000000000B00000000101VTbl_623E1838;
        pCMe->m_pVTblIMem = &g_x00000000000000000000B00000000102VTbl_623E1838;
        pCMe->m_pVTblIVirtual = &g_x00000000000000000000B00000000103VTbl_623E1838;

        pCMe->m_iBlockNum = 0;
        pCMe->m_iHeapSize = 0;
        pCMe->m_iAllocSize = 0;
        pCMe->m_pHeapStart = 0;
        pCMe->m_pHeapBreak = 0;
        pCMe->m_pHeapEnd = 0;
        pCMe->m_pFreeList = 0;
        pCMe->m_mutex = 0;

        pCMe->m_pIMemMgr= 0;
        pCMe->m_pISys->pVTbl->QueryInterface(pCMe->m_pISys, &IID_IEcoInterfaceBus1, (voidptr_t)&pIBus);
        result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1, 0, &IID_IEcoMemoryManager1, (void**) &pCMe->m_pIMemMgr);
        if (result != 0 || pCMe->m_pIMemMgr == 0) {
            return result;
        }
#ifdef ECO_BCM283X
        pCMe->m_pIProperty = 0;
        result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoIPCCMailbox1, 0, &IID_IEcoIPCCMailbox1, (voidptr_t*) &pCMe->m_pIProperty);
#endif
    }
    else {
        pCMe->m_cRef++;
    }
    *ppIMemMgr = (IEcoMemoryManager1*)pCMe;
    return 0;
}

/*
 *
 * <сводка>
 *   Функция Delete
 * </сводка>
 *
 * <описание>
 *   Функция освобождения экземпляра
 * </описание>
 *
 */
void ECOCALLMETHOD deleteCEcoMemoryManager1Lab_623E1838(/* in */ IEcoMemoryManager1* pIMemMgr) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)pIMemMgr;*/
}
