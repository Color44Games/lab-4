#include <iostream>
#include <string>

#include "../sequence/Exceptions.hpp"
#include "../sequence/MutableArraySequence.hpp"
#include "LazySequence.hpp"
#include "Stream.hpp"
#include "StreamSort.hpp"

#ifdef _WIN32
#include <windows.h>
#undef GetMessage
#endif

// Глобальные счетчики числа тестов
int total_tests_run = 0;
int total_tests_passed = 0;

// Функция для проверки условий и вывода результатов
void AssertTest(bool condition, const std::string& test_name) {
    total_tests_run++;
    if (condition) {
        total_tests_passed++;
        std::cout << "[ OK ] " << test_name << std::endl;
    } else {
        std::cerr << "[FAIL] " << test_name << std::endl;
    }
}

// Вспомогательное правило для генерации бесконечной последовательности Фибоначчи
int FibonacciRule(Sequence<int>* seq) {
    int len = seq->GetLength();
    return seq->Get(len - 1) + seq->Get(len - 2);
}

// ============================================================================
// ТЕСТЫ ДЛЯ LazySequence (КОНЕЧНЫЙ РЕЖИМ)
// ============================================================================

void TestLazySequence_DefaultConstructor() {
    LazySequence<int> emptySeq;
    AssertTest(emptySeq.GetLength() == 0, "LazySequence: Конструктор по умолчанию / пустая длина");
}

void TestLazySequence_ArrayConstructor() {
    int arr[] = {10, 20, 30, 40};
    LazySequence<int> lazyFromArr(arr, 4);
    AssertTest(lazyFromArr.GetLength() == 4 && lazyFromArr.Get(2) == 30, "LazySequence: Создание из обычного массива");
}

void TestLazySequence_LazyMaterializationCheck() {
    MutableArraySequence<int> seq;
    seq.Append(5);
    seq.Append(15);
    seq.Append(25);

    LazySequence<int> lazyFromSeq(&seq);
    AssertTest(lazyFromSeq.GetMaterializedCount() == 0, "LazySequence: Элементы не материализуются до обращения");
}

void TestLazySequence_MaterializationOnGet() {
    MutableArraySequence<int> seq;
    seq.Append(5);
    seq.Append(15);
    seq.Append(25);

    LazySequence<int> lazyFromSeq(&seq);
    int val = lazyFromSeq.Get(1);
    AssertTest(val == 15 && lazyFromSeq.GetMaterializedCount() == 2, "LazySequence: Материализация при вызове Get()");
}

void TestLazySequence_CopyConstructor() {
    MutableArraySequence<int> seq;
    seq.Append(5);
    seq.Append(15);
    seq.Append(25);

    LazySequence<int> lazyFromSeq(&seq);
    lazyFromSeq.Get(1);

    LazySequence<int> copySeq(lazyFromSeq);
    AssertTest(copySeq.GetLength() == 3 && copySeq.Get(2) == 25, "LazySequence: Конструктор копирования");
}

void TestLazySequence_GetFirstGetLast() {
    MutableArraySequence<int> seq;
    seq.Append(5);
    seq.Append(15);
    seq.Append(25);

    LazySequence<int> lazyFromSeq(&seq);
    AssertTest(lazyFromSeq.GetFirst() == 5 && lazyFromSeq.GetLast() == 25, "LazySequence: GetFirst() и GetLast()");
}

void TestLazySequence_GetSubsequence() {
    int arr[] = {10, 20, 30, 40};
    LazySequence<int> seqFromArr(arr, 4);
    Sequence<int>* sub = seqFromArr.GetSubsequence(1, 2);
    AssertTest(sub->GetLength() == 2 && sub->Get(0) == 20 && sub->Get(1) == 30, "LazySequence: Метод GetSubsequence()");
    delete sub;
}


// ============================================================================
// ТЕСТЫ ДЛЯ LazySequence (БЕСКОНЕЧНОСТЬ И МЕТОДЫ МОДИФИКАЦИИ)
// ============================================================================

void TestLazySequence_InfiniteFibonacci() {
    MutableArraySequence<int> fibWindow;
    fibWindow.Append(0);
    fibWindow.Append(1);

    LazySequence<int> fibSeq(FibonacciRule, &fibWindow, Ordinal::Omega());
    AssertTest(fibSeq.Get(0) == 0 && fibSeq.Get(4) == 3 && fibSeq.Get(6) == 8,
               "LazySequence: Бесконечная генерация (Фибоначчи)");
}

void TestLazySequence_GetLengthExceptionOnInfinite() {
    MutableArraySequence<int> fibWindow;
    fibWindow.Append(0);
    fibWindow.Append(1);

    LazySequence<int> fibSeq(FibonacciRule, &fibWindow, Ordinal::Omega());
    try {
        fibSeq.GetLength();
        AssertTest(false, "LazySequence: Ожидалось исключение");
    } catch (const LazySequenceError& e) {
        AssertTest(true, "LazySequence: LazySequenceError при вызове GetLength()");
    }
}

void TestLazySequence_GetLastExceptionOnInfinite() {
    MutableArraySequence<int> fibWindow;
    fibWindow.Append(0);
    fibWindow.Append(1);

    LazySequence<int> fibSeq(FibonacciRule, &fibWindow, Ordinal::Omega());
    try {
        fibSeq.GetLast();
        AssertTest(false, "LazySequence: Ожидалось исключение");
    } catch (const LazySequenceError& e) {
        AssertTest(true, "LazySequence: LazySequenceError при вызове GetLast()");
    }
}

void TestLazySequence_Append() {
    int baseArr[] = {1, 2};
    LazySequence<int> baseSeq(baseArr, 2);
    Sequence<int>* appended = baseSeq.Append(99);
    AssertTest(appended->GetLength() == 3 && appended->Get(2) == 99, "LazySequence: Операция Append()");
    delete appended;
}

void TestLazySequence_InsertAt() {
    int baseArr[] = {1, 2};
    LazySequence<int> baseSeq(baseArr, 2);
    Sequence<int>* inserted = baseSeq.InsertAt(50, 1);
    AssertTest(inserted->GetLength() == 3 && inserted->Get(1) == 50, "LazySequence: Операция InsertAt()");
    delete inserted;
}

void TestLazySequence_RemoveAt() {
    int baseArr[] = {1, 2};
    LazySequence<int> baseSeq(baseArr, 2);
    LazySequence<int>* removed = baseSeq.RemoveAt(0);
    AssertTest(removed->GetLength() == 1 && removed->Get(0) == 2, "LazySequence: Операция RemoveAt()");
    delete removed;
}


// ============================================================================
// ТЕСТЫ ДЛЯ Stream
// ============================================================================

void TestSequenceInputStream_Read() {
    MutableArraySequence<int> list;
    list.Append(100);
    list.Append(200);

    SequenceInputStream<int> inStream(&list);
    inStream.Open();

    AssertTest(!inStream.IsEndOfStream() && inStream.Read() == 100, "Stream: Чтение из SequenceInputStream");
    AssertTest(inStream.Read() == 200 && inStream.IsEndOfStream(), "Stream: Достижение конца SequenceInputStream");
    inStream.Close();
}

void TestSequenceOutputStream_Write() {
    SequenceOutputStream<int> outStream(nullptr);
    outStream.Open();
    outStream.Write(7);
    outStream.Write(14);
    outStream.Write(21);

    Sequence<int>* outSeq = outStream.GetSequence();
    AssertTest(outSeq->GetLength() == 3 && outSeq->Get(1) == 14, "Stream: Запись в SequenceOutputStream");
    outStream.Close();
}

void TestStringInputStream_Read() {
    StringInputStream strIn("Hi!");
    strIn.Open();
    AssertTest(strIn.Read() == 'H' && strIn.Read() == 'i' && strIn.Read() == '!',
               "Stream: Чтение из StringInputStream");
    AssertTest(strIn.IsEndOfStream(), "Stream: Конец потока StringInputStream");
    strIn.Close();
}

void TestStringOutputStream_Write() {
    StringOutputStream strOut;
    strOut.Open();
    strOut.Write('O');
    strOut.Write('K');
    AssertTest(strOut.GetString() == "OK", "Stream: Сборка строки через StringOutputStream");
    strOut.Close();
}


// ============================================================================
// ТЕСТЫ ДЛЯ СОРТИРОВКИ (Sorter)
// ============================================================================

void TestSorter_InsertionSortInt() {
    MutableArraySequence<int> rawInsert;
    rawInsert.Append(5);
    rawInsert.Append(1);
    rawInsert.Append(9);
    rawInsert.Append(3);

    SequenceInputStream<int> inInsert(&rawInsert);
    SequenceOutputStream<int> outInsert(nullptr);
    inInsert.Open();
    outInsert.Open();

    Sorter<int>::InsertionSort(inInsert, outInsert);

    Sequence<int>* resInsert = outInsert.GetSequence();
    AssertTest(resInsert->GetLength() == 4 && resInsert->Get(0) == 1 && resInsert->Get(1) == 3 &&
                   resInsert->Get(2) == 5 && resInsert->Get(3) == 9,
               "Sorter: InsertionSort (int)");
}

void TestSorter_MergeSortDouble() {
    MutableArraySequence<double> rawMerge;
    rawMerge.Append(4.4);
    rawMerge.Append(-1.2);
    rawMerge.Append(0.0);
    rawMerge.Append(2.2);

    SequenceInputStream<double> inMerge(&rawMerge);
    SequenceOutputStream<double> outMerge(nullptr);
    inMerge.Open();
    outMerge.Open();

    Sorter<double>::MergeSort(inMerge, outMerge);

    Sequence<double>* resMerge = outMerge.GetSequence();
    AssertTest(
        resMerge->Get(0) == -1.2 && resMerge->Get(1) == 0.0 && resMerge->Get(2) == 2.2 && resMerge->Get(3) == 4.4,
        "Sorter: MergeSort (double)");
}

void TestSorter_MergeSortCharString() {
    StringInputStream textIn("dcba");
    StringOutputStream textOut;
    textIn.Open();
    textOut.Open();

    Sorter<char>::MergeSort(textIn, textOut);
    AssertTest(textOut.GetString() == "abcd", "Sorter: Cортировка символов строки (MergeSort)");
}

void TestSorter_EmptyStream() {
    MutableArraySequence<int> emptyRaw;
    SequenceInputStream<int> emptyIn(&emptyRaw);
    SequenceOutputStream<int> emptyOut(nullptr);
    emptyIn.Open();
    emptyOut.Open();

    Sorter<int>::MergeSort(emptyIn, emptyOut);
    AssertTest(emptyOut.GetSequence()->GetLength() == 0, "Sorter: обработка пустого потока");
}

void TestSorter_SingleElementStream() {
    MutableArraySequence<int> singleRaw;
    singleRaw.Append(42);
    SequenceInputStream<int> singleIn(&singleRaw);
    SequenceOutputStream<int> singleOut(nullptr);
    singleIn.Open();
    singleOut.Open();

    Sorter<int>::InsertionSort(singleIn, singleOut);
    AssertTest(singleOut.GetSequence()->GetLength() == 1 && singleOut.GetSequence()->Get(0) == 42,
               "Sorter: Обработка потока из 1 элемента");
}


// ============================================================================
// ЗАПУСК ТЕСТОВ
// ============================================================================

int main() {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    std::cout << "=== LazySequence (Конечный режим) ===" << std::endl;
    TestLazySequence_DefaultConstructor();
    TestLazySequence_ArrayConstructor();
    TestLazySequence_LazyMaterializationCheck();
    TestLazySequence_MaterializationOnGet();
    TestLazySequence_CopyConstructor();
    TestLazySequence_GetFirstGetLast();
    TestLazySequence_GetSubsequence();

    std::cout << "\n=== LazySequence (Бесконечность и методы) ===" << std::endl;
    TestLazySequence_InfiniteFibonacci();
    TestLazySequence_GetLengthExceptionOnInfinite();
    TestLazySequence_GetLastExceptionOnInfinite();
    TestLazySequence_Append();
    TestLazySequence_InsertAt();
    TestLazySequence_RemoveAt();

    std::cout << "\n=== Stream ===" << std::endl;
    TestSequenceInputStream_Read();
    TestSequenceOutputStream_Write();
    TestStringInputStream_Read();
    TestStringOutputStream_Write();

    std::cout << "\n=== Sorter ===" << std::endl;
    TestSorter_InsertionSortInt();
    TestSorter_MergeSortDouble();
    TestSorter_MergeSortCharString();
    TestSorter_EmptyStream();
    TestSorter_SingleElementStream();

    std::cout << "\n=========================================" << std::endl;
    std::cout << "Всего тестов: " << total_tests_run << std::endl;
    std::cout << "Успешно пройдено:     " << total_tests_passed << " / " << total_tests_run << std::endl;
    std::cout << "=========================================" << std::endl;

    if (total_tests_passed == total_tests_run) {
        std::cout << "Все тесты выполнены успешно." << std::endl;
    } else {
        std::cout << "Обнаружены ошибки." << std::endl;
    }

    std::cout << "=========================================" << std::endl;

    return (total_tests_passed == total_tests_run) ? 0 : 1;
}