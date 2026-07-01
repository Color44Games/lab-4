#include <iostream>
#include <limits>
#include <string>

#include "../sequence/Exceptions.hpp"
#include "../sequence/MutableArraySequence.hpp"
#include "../src/Generator.hpp"
#include "../src/LazySequence.hpp"
#include "../src/Ordinal.hpp"
#include "../src/Stream.hpp"
#include "../src/StreamSort.hpp"


#ifdef _WIN32
#include <windows.h>
#undef GetMessage
#endif

// ============================================================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ВВОДА
// ============================================================================

int ReadInt(const std::string& text) {
    int value;
    std::cout << text;
    std::cin >> value;

    while (std::cin.fail()) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Ошибка ввода. Введите целое число: ";
        std::cin >> value;
    }

    return value;
}

std::string ReadString(const std::string& text) {
    std::string value;
    std::cout << text;
    std::getline(std::cin, value);
    return value;
}

// Правила генерации для LazySequence
int FibonacciRule(Sequence<int>* seq) {
    int len = seq->GetLength();
    return seq->Get(len - 1) + seq->Get(len - 2);
}

int IncrementRule(Sequence<int>* seq) {
    return seq->Get(seq->GetLength() - 1) + 1;
}

// ============================================================================
// РАБОТА С LazySequence
// ============================================================================
void LazySequenceMenu() {
    LazySequence<int>* lazySeq = nullptr;
    MutableArraySequence<int>* initWindow = nullptr;

    int command = -1;

    while (command != 0) {
        std::cout << "\n=== LAZY SEQUENCE ===" << std::endl;
        std::cout << "1) Создать бесконечную последовательность Фибоначчи" << std::endl;
        std::cout << "2) Создать бесконечную прогрессию (+1)" << std::endl;
        std::cout << "3) Обратиться к элементу по индексу" << std::endl;
        std::cout << "4) Посмотреть количество уже материализованных элементов" << std::endl;
        std::cout << "0) Вернуться в главное меню" << std::endl;

        command = ReadInt("Ваш выбор: ");


        switch (command) {
            case 1: {
                try {
                    delete lazySeq;
                    delete initWindow;
                    initWindow = new MutableArraySequence<int>();
                    initWindow->Append(0);
                    initWindow->Append(1);

                    lazySeq = new LazySequence<int>(FibonacciRule, initWindow, Ordinal::Omega());
                } catch (const Exception& e) {
                    std::cout << "Ошибка: " << e.GetMessage() << "\n";
                }
                break;
            }
            case 2: {
                try {
                    delete lazySeq;
                    delete initWindow;
                    initWindow = new MutableArraySequence<int>();
                    initWindow->Append(1);

                    lazySeq = new LazySequence<int>(IncrementRule, initWindow, Ordinal::Omega());
                } catch (const Exception& e) {
                    std::cout << "Ошибка: " << e.GetMessage() << "\n";
                }
                break;
            }
            case 3: {
                try {
                    if (!lazySeq) {
                        std::cout << "Сначала создайте последовательность (пункт 1 или 2)\n";
                        break;
                    }

                    int idx = ReadInt("Введите индекс для чтения: ");
                    if (idx < 0) {
                        std::cout << "Индекс не может быть отрицательным.\n";
                        break;
                    }
                    int val = lazySeq->Get(idx);
                    std::cout << "Значение элемента [" << idx << "] = " << val << std::endl;
                } catch (const Exception& e) {
                    std::cout << "Ошибка: " << e.GetMessage() << "\n";
                }
                break;
            }
            case 4: {
                try {
                    if (!lazySeq) {
                        std::cout << "Последовательность не инициализирована\n";
                        break;
                    }

                    std::cout << "Материализовано элементов в памяти: " << lazySeq->GetMaterializedCount() << std::endl;
                } catch (const Exception& e) {
                    std::cout << "Ошибка: " << e.GetMessage() << "\n";
                }
                break;
            }
            case 0:
                break;
            default:
                std::cout << "Неверный номер команды\n";
        }
    }

    delete lazySeq;
    delete initWindow;
}

// ============================================================================
// РАБОТА С Stream
// ============================================================================
void StreamMenu() {
    int command = -1;

    while (command != 0) {
        std::cout << "\n=== STREAM ===" << std::endl;
        std::cout << "1) Демонстрация работы SequenceInputStream / SequenceOutputStream (Числа)" << std::endl;
        std::cout << "2) Демонстрация работы StringInputStream / StringOutputStream (Строки/Символы)" << std::endl;
        std::cout << "0) Вернуться в главное меню" << std::endl;

        command = ReadInt("Ваш выбор: ");

        switch (command) {
            case 1: {
                try {
                    int count = ReadInt("Количество чисел в потоке: ");
                    MutableArraySequence<int> sourceList;
                    for (int i = 0; i < count; i++) {
                        sourceList.Append(ReadInt("Элемент [" + std::to_string(i) + "]: "));
                    }

                    SequenceInputStream<int> inStream(&sourceList);
                    SequenceOutputStream<int> outStream(nullptr);
                    inStream.Open();
                    outStream.Open();

                    while (!inStream.IsEndOfStream()) {
                        int val = inStream.Read();
                        outStream.Write(val);
                    }

                    inStream.Close();
                    outStream.Close();

                    Sequence<int>* resultSeq = outStream.GetSequence();
                    std::cout << "Результат из выходного потока: ";
                    for (int i = 0; i < resultSeq->GetLength(); i++) {
                        std::cout << resultSeq->Get(i) << " ";
                    }
                    std::cout << std::endl;
                } catch (const Exception& e) {
                    std::cout << "Ошибка: " << e.GetMessage() << "\n";
                }
                break;
            }
            case 2: {
                try {
                    std::string text = ReadString("Введите строку: ");

                    StringInputStream strIn(text);
                    StringOutputStream strOut;
                    strIn.Open();
                    strOut.Open();

                    while (!strIn.IsEndOfStream()) {
                        char symbol = strIn.Read();
                        strOut.Write(symbol);
                    }

                    strIn.Close();
                    strOut.Close();

                    std::cout << "Полученная из выходного потока строка: " << strOut.GetString() << std::endl;
                } catch (const Exception& e) {
                    std::cout << "Ошибка: " << e.GetMessage() << "\n";
                }
                break;
            }
            case 0:
                break;
            default:
                std::cout << "Неверный номер команды\n";
        }
    }
}

// ============================================================================
// РАБОТА С StreamSort
// ============================================================================
void SortMenu() {
    try {
        std::cout << "\n=== ПОТОКОВАЯ СОРТИРОВКА ДАННЫХ ===" << std::endl;

        int count = ReadInt("Введите размер последовательности чисел для сортировки: ");

        while (count <= 0) {
            std::cout << "Размер должен быть больше 0\n";
            count = ReadInt("Введите размер последовательности чисел для сортировки: ");
        }

        MutableArraySequence<int> rawData;
        for (int i = 0; i < count; i++) {
            rawData.Append(ReadInt("Число №" + std::to_string(i + 1) + ": "));
        }

        std::cout << "\nВыберите алгоритм сортировки:" << std::endl;
        std::cout << "1) Сортировка вставками (Insertion Sort)" << std::endl;
        std::cout << "2) Сортировка слиянием (Merge Sort)" << std::endl;

        int algo = ReadInt("Ваш выбор: ");

        SequenceInputStream<int> inStream(&rawData);
        SequenceOutputStream<int> outStream(nullptr);
        inStream.Open();
        outStream.Open();

        if (algo == 1) {
            Sorter<int>::InsertionSort(inStream, outStream);
            std::cout << "Выполнена InsertionSort\n";
        } else if (algo == 2) {
            Sorter<int>::MergeSort(inStream, outStream);
            std::cout << "Выполнена MergeSort\n";
        } else {
            std::cout << "Неизвестный номер алгоритма. Сортировка отменена.\n";
            inStream.Close();
            outStream.Close();
            return;
        }

        inStream.Close();
        outStream.Close();

        Sequence<int>* sortedData = outStream.GetSequence();
        std::cout << "Отсортированная последовательность: ";
        for (int i = 0; i < sortedData->GetLength(); i++) {
            std::cout << sortedData->Get(i) << " ";
        }
        std::cout << std::endl;
    } catch (const Exception& e) {
        std::cout << "Ошибка: " << e.GetMessage() << "\n";
    }
}

// ============================================================================
// ОСНОВНОЙ ЦИКЛ ПРОГРАММЫ
// ============================================================================
int main() {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    int mainCommand = -1;

    while (mainCommand != 0) {
        std::cout << "\n=======================================" << std::endl;
        std::cout << "        ГЛАВНОЕ УПРАВЛЯЮЩЕЕ МЕНЮ       " << std::endl;
        std::cout << "=======================================" << std::endl;
        std::cout << "1) Работа с Lazy Sequence (Ленивые структуры)" << std::endl;
        std::cout << "2) Работа с потоками данных (InputStream/OutputStream)" << std::endl;
        std::cout << "3) Сортировка данных через потоки (Stream Sorter)" << std::endl;
        std::cout << "0) Завершить выполнение программы" << std::endl;
        std::cout << "=======================================" << std::endl;

        mainCommand = ReadInt("Ваш выбор: ");

        switch (mainCommand) {
            case 1:
                LazySequenceMenu();
                break;
            case 2:
                StreamMenu();
                break;
            case 3:
                SortMenu();
                break;
            case 0:
                std::cout << "Программа успешно завершена\n";
                break;
            default:
                std::cout << "Неверный номер команды\n";
        }
    }

    return 0;
}