/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   EcoVFB1
 * </сводка>
 *
 * <описание>
 *   Данный исходный файл является точкой входа
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2018 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */


/* Eco OS */
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"
#include "IdEcoMemoryManager1Lab.h"
#include "IEcoVirtualMemory1.h"
#include "IdEcoInterfaceBus1.h"
#include "IdEcoFileSystemManagement1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "IdEcoIPCCMailbox1.h"
#include "IdEcoVFB1.h"
#include "IEcoVBIOS1Video.h"
#include "DefEcoIPCCMailbox1BCM283x.h"
#include "MemoryManagerUnitTest.h"

/* Начало свободного участка памяти */
extern char_t __heap_start__;

/* Указатель на интерфейсы */
IEcoVBIOS1Video* g_pIVideo = 0;
IEcoIPCCMailbox1* g_pIMailbox = 0;



/*
 *
 * <сводка>
 *   Функция SetScreenResolution
 * </сводка>
 *
 * <описание>
 *   Функция изменяет разрешение экрана через интерфейс почтового ящика
 *   прошивки (IEcoIPCCMailbox1).
 * </описание>
 *
 */
void SetScreenResolution(uint32_t width, uint32_t height) {
    uint32_t buffer[5] = { 0 };
    if (g_pIMailbox == 0) {
        return;
    }
    /* Установка физического разрешения экрана */
    g_pIMailbox->pVTbl->ProcessingByArgs(g_pIMailbox, ECO_MB_CHANNEL_PROPERTY_ARM, &buffer[0], 5, ECO_MB_CHANNEL_PROPERTY_SET_PHYSICAL_WIDTH_HEIGHT, 8, 8, width, height);
    /* Установка виртуального разрешения экрана */
    g_pIMailbox->pVTbl->ProcessingByArgs(g_pIMailbox, ECO_MB_CHANNEL_PROPERTY_ARM, &buffer[0], 5, ECO_MB_CHANNEL_PROPERTY_SET_VIRTUAL_WIDTH_HEIGHT, 8, 8, width, height);
}

/*
 *
 * <сводка>
 *   Функция EcoMain
 * </сводка>
 *
 * <описание>
 *   Функция EcoMain - точка входа
 * </описание>
 *
 */

int16_t EcoMain(IEcoUnknown* pIUnk) {
    int16_t result = -1;
    /* Указатель на системный интерфейс */
    IEcoSystem1* pISys = 0;
    /* Указатель на интерфейс работы с системной интерфейсной шиной */
    IEcoInterfaceBus1* pIBus = 0;
    /* Указатель на интерфейс работы с памятью */
    IEcoMemoryAllocator1* pIMem = 0;
    MemoryManagerTestResults testResults = {0};
    uint32_t failLineLength = 0;
    char_t failLineText[32];
    IEcoMemoryManager1* pIMemMgr = 0;
    IEcoInterfaceBus1MemExt* pIMemExt = 0;
    IEcoVirtualMemory1* pIVrtMem = 0;
    /* Указатель на интерфейс для работы c буфером кадров видеоустройства */
    IEcoVFB1* pIVFB = 0;
    ECO_VFB_1_SCREEN_MODE xScreenMode = {0};
    IEcoVBIOS1Video* pIVideo = 0;

    char_t* strHello = "Hello, World!";
    uint16_t offset = 0;
    uint16_t x1 = 0;
    uint16_t y1 = 32;
    uint16_t x2 = 70;
    byte_t color = 170; /* 3-3-2 bit RGB */

    /* Создание экземпляра интерфейсной шины */
    result = GetIEcoComponentFactoryPtr_00000000000000000000000042757331->pVTbl->Alloc(GetIEcoComponentFactoryPtr_00000000000000000000000042757331, 0, 0, &IID_IEcoInterfaceBus1, (void **)&pIBus);
    /* Проверка */
    if (result != 0 && pIBus == 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Регистрация статического компонента для работы с памятью */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMemoryManager1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_0000000000000000000000004D656D31);
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMemoryManager1Lab, (IEcoUnknown*)GetIEcoComponentFactoryPtr_81589BFED0B84B1194524BEE623E1838);
    /* Проверка */
    if (result != 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Регистрация статического компонента для работы с ящиком прошивки */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoIPCCMailbox1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_F10BC39A4F2143CF8A1E104650A2C302);
    /* Проверка */
    if (result != 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Запрос расширения интерфейсной шины */
    result = pIBus->pVTbl->QueryInterface(pIBus, &IID_IEcoInterfaceBus1MemExt, (void**)&pIMemExt);
    if (result == 0 && pIMemExt != 0) {
        /* Установка расширения менаджера памяти */
        pIMemExt->pVTbl->set_Manager(pIMemExt, &CID_EcoMemoryManager1Lab);
        //pIMemExt->pVTbl->set_Manager(pIMemExt, &CID_EcoMemoryManager1Lab);
        /* Установка разрешения расширения пула */
        pIMemExt->pVTbl->set_ExpandPool(pIMemExt, 1);
    }

    /* Получение интерфейса управления памятью */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1Lab, 0, &IID_IEcoMemoryManager1, (void**)&pIMemMgr);
    //pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1Lab, 0, &IID_IEcoMemoryManager1, (void**) &pIMemMgr);
    if (result != 0 || pIMemMgr == 0) {
        /* Возврат в случае ошибки */
        return result;
    }

    /* Выделение области памяти 512 КБ */
    pIMemMgr->pVTbl->Init(pIMemMgr, &__heap_start__, 0x080000);
    result = pIMemMgr->pVTbl->QueryInterface(
        pIMemMgr,
        &IID_IEcoMemoryAllocator1,
        (void**)&pIMem
    );
    if (result != 0 || pIMem == 0) {
        return result;
    }
    
    
    /* Запуск модульных тестов менеджера памяти */
    result = RunMemoryManagerUnitTests(pIMem, pIMemMgr, &testResults);
    if (result != 0) {
        testResults.memorymanagerTestResult = -1;
    }
    
    
    /* Получение интерфейса для работы с виртуальной памятью */
    result = pIMemMgr->pVTbl->QueryInterface(pIMemMgr, &IID_IEcoVirtualMemory1, (void**)&pIVrtMem);
    if (result == 0 && pIVrtMem != 0) {
        /* Инициализация виртуальной памяти */
        result = pIVrtMem->pVTbl->Init(pIVrtMem);
        /* TO DO */
    }
    /* Регистрация статического компонента для работы с VBF */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoVFB1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_939B1DCDB6404F7D9C072291AF252188);
    /* Проверка */
    if (result != 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Получение интерфейса для работы с почтовым ящиком прошивки */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoIPCCMailbox1, 0, &IID_IEcoIPCCMailbox1, (void**) &g_pIMailbox);
    /* Проверка */
    if (result != 0 || g_pIMailbox == 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Получение интерфейса для работы с видео сервисами VBF */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoVFB1, 0, &IID_IEcoVFB1, (void**) &pIVFB);
    /* Проверка */
    if (result != 0 || pIVFB == 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Получение информации о текущем режиме экрана */
    /* Смена разрешения экрана на 1280x720 через почтовый ящик */
    SetScreenResolution(1280, 720);
    result = pIVFB->pVTbl->get_Mode(pIVFB, &xScreenMode);
    pIVFB->pVTbl->Create(pIVFB, 0, 0, xScreenMode.Width, xScreenMode.Height);
    result = pIVFB->pVTbl->QueryInterface(pIVFB, &IID_IEcoVBIOS1Video, (void**) &pIVideo);

    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 5, CHARACTER_ATTRIBUTE_FORE_COLOR_WHITTE, strHello, 13);
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 7,
        testResults.test1Result == 1 ? CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN : CHARACTER_ATTRIBUTE_FORE_COLOR_RED,
        testResults.test1Result == 1 ? "TEST 1: PASS" : "TEST 1: FAIL", 12);

    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 8,
        testResults.test2Result == 1 ? CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN : CHARACTER_ATTRIBUTE_FORE_COLOR_RED,
        testResults.test2Result == 1 ? "TEST 2: PASS" : "TEST 2: FAIL", 12);

    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 9,
        testResults.test3Result == 1 ? CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN : CHARACTER_ATTRIBUTE_FORE_COLOR_RED,
        testResults.test3Result == 1 ? "TEST 3: PASS" : "TEST 3: FAIL", 12);

    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 10,
        testResults.test4Result == 1 ? CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN : CHARACTER_ATTRIBUTE_FORE_COLOR_RED,
        testResults.test4Result == 1 ? "TEST 4: PASS" : "TEST 4: FAIL", 12);
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 11,
        testResults.test5Result == 1 ? CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN : CHARACTER_ATTRIBUTE_FORE_COLOR_RED,
        testResults.test5Result == 1 ? "TEST 5: PASS" : "TEST 5: FAIL", 12);
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 12,
        testResults.test6Result == 1 ? CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN : CHARACTER_ATTRIBUTE_FORE_COLOR_RED,
        testResults.test6Result == 1 ? "TEST 6: PASS" : "TEST 6: FAIL", 12);

    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 13,
        testResults.test7Result == 1 ? CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN : CHARACTER_ATTRIBUTE_FORE_COLOR_RED,
        testResults.test7Result == 1 ? "TEST 7: PASS" : "TEST 7: FAIL", 12);

    /* Строка первой проваленной проверки (если тесты не прошли) */
    failLineLength = MemoryManagerFormatFailLine(&testResults, failLineText);
    if (failLineLength > 0) {
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 14, CHARACTER_ATTRIBUTE_FORE_COLOR_RED, failLineText, failLineLength);
    }
    
    if (testResults.memorymanagerTestResult == 1) {
        pIVideo->pVTbl->WriteString(
            pIVideo, 0, 0, 4, 6,
            CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN,
            "MEMORY MANAGER TEST: PASS", 25
        );
    }
    else {
        pIVideo->pVTbl->WriteString(
            pIVideo, 0, 0, 4, 6,
            CHARACTER_ATTRIBUTE_FORE_COLOR_RED,
            "MEMORY MANAGER TEST: FAIL", 25
        );
    }

    /* Вывод 1 строки "Эко ОС!!!" - кодовая страница 1251 */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 1, CHARACTER_ATTRIBUTE_FORE_COLOR_YELLOW, "\xdd\xea\xee\x20\xce\xd1\x21\x21\x21", 9);

    /* Рисуем линию - подчеркивание */
    for (offset = x1; offset <= x2; offset++) {
        pIVideo->pVTbl->WriteDot(pIVideo, color, 0, offset, y1);
    }

    /* Вывод 4 строки "Привет Мир!" */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 4, CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN, "\xcf\xf0\xe8\xe2\xe5\xf2\x20\xcc\xe8\xf0\x21", 11);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 4, 5, CHARACTER_ATTRIBUTE_FORE_COLOR_WHITTE, strHello, 13);

    /* Возврат разрешения экрана на 640x480 через почтовый ящик */
    SetScreenResolution(640, 480);
    result = pIVFB->pVTbl->get_Mode(pIVFB, &xScreenMode);
    pIVFB->pVTbl->Create(pIVFB, 0, 0, xScreenMode.Width, xScreenMode.Height);


    while(1) {
        asm volatile ("NOP\n\t" ::: "memory");
    }

Release:

    /* Освобождение интерфейса для работы с почтовым ящиком прошивки */
    if (g_pIMailbox != 0) {
        g_pIMailbox->pVTbl->Release(g_pIMailbox);
    }

    /* Освобождение интерфейса для работы с интерфейсной шиной */
    if (pIBus != 0) {
        pIBus->pVTbl->Release(pIBus);
    }

    /* Освобождение интерфейса работы с памятью */
    if (pIMem != 0) {
        pIMem->pVTbl->Release(pIMem);
    }

    /* Освобождение интерфейса VFB */
    if (pIVFB != 0) {
        pIVFB->pVTbl->Release(pIVFB);
    }

    /* Освобождение системного интерфейса */
    if (pISys != 0) {
        pISys->pVTbl->Release(pISys);
    }

    return result;
}
