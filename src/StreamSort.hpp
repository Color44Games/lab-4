#pragma once

#include "../sequence/Exceptions.hpp"
#include "../sequence/MutableArraySequence.hpp"
#include "Stream.hpp"


template <class T>
class Sorter {
private:
    // Вспомогательный метод для MergeInternal
    static void Merge(MutableArraySequence<T>& arr, int left, int mid, int right) {
        int n1 = mid - left + 1;
        int n2 = right - mid;

        // Временные последовательности для левой и правой половин
        MutableArraySequence<T> left_part(n1);
        MutableArraySequence<T> right_part(n2);

        for (int i = 0; i < n1; i++) {
            left_part[i] = arr[left + i];
        }

        for (int j = 0; j < n2; j++) {
            right_part[j] = arr[mid + 1 + j];
        }

        int i = 0;
        int j = 0;
        int k = left;

        // Добавляем элементы обратно в arr в порядке возрастания
        while (i < n1 && j < n2) {
            if (left_part[i] <= right_part[j]) {
                arr[k] = left_part[i];
                i++;
            } else {
                arr[k] = right_part[j];
                j++;
            }
            k++;
        }

        // Дописываем оставшиеся элементы, если они есть
        while (i < n1) {
            arr[k] = left_part[i];
            i++;
            k++;
        }
        while (j < n2) {
            arr[k] = right_part[j];
            j++;
            k++;
        }
    }

    static void MergeSortInternal(MutableArraySequence<T>& arr, int left, int right) {
        if (left < right) {
            int mid = left + (right - left) / 2;

            MergeSortInternal(arr, left, mid);       // Сортируем левую часть
            MergeSortInternal(arr, mid + 1, right);  // Сортируем правую часть
            Merge(arr, left, mid, right);            // Соединяем их вместе
        }
    }

public:
    static void InsertionSort(InputStream<T>& src, OutputStream<T>& dest) {
        MutableArraySequence<T> buffer;

        // Записываем данные из потока в буфер
        while (!src.IsEndOfStream()) {
            buffer.Append(src.Read());
        }

        // Сортируем данные
        int n = buffer.GetLength();
        for (int i = 0; i < n - 1; i++) {
            T temp = buffer[i + 1];
            int j = i;

            while (j >= 0 && buffer[j] > temp) {
                buffer[j + 1] = buffer[j];
                j--;
            }
            buffer[j + 1] = temp;
        }

        // Записываем полученные данные в поток
        for (int i = 0; i < n; ++i) {
            dest.Write(buffer[i]);
        }
    }

    static void MergeSort(InputStream<T>& src, OutputStream<T>& dest) {
        MutableArraySequence<T> buffer;

        // Записываем данные из потока в буфер
        while (!src.IsEndOfStream()) {
            buffer.Append(src.Read());
        }

        // Сортируем данные
        if (buffer.GetLength() > 0) {
            MergeSortInternal(buffer, 0, buffer.GetLength() - 1);
        }

        // Записываем полученные данные в поток
        for (int i = 0; i < buffer.GetLength(); i++) {
            dest.Write(buffer[i]);
        }
    }
};