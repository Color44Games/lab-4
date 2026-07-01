#pragma once

#include <fstream>
#include <string>

#include "../sequence/Exceptions.hpp"
#include "../sequence/Sequence.hpp"
#include "LazySequence.hpp"


// Базовый абстрактный класс для чтеня данных
template <class T>
class InputStream {
public:
    // Деструктор
    virtual ~InputStream() = default;

    // Декомпозиция
    virtual bool IsEndOfStream() const = 0;
    virtual T Read() = 0;
    virtual int GetPosition() const = 0;
    virtual bool IsCanSeek() const = 0;
    virtual int Seek(int index) = 0;
    virtual bool IsCanGoBack() const = 0;

    // Операции
    virtual void Open() = 0;
    virtual void Close() = 0;
};

// Базовый абстрактный класс для записи данных
template <class T>
class OutputStream {
public:
    // Деструктор
    virtual ~OutputStream() = default;

    // Декомпозиция
    virtual int GetPosition() const = 0;

    // Операции
    virtual int Write(T item) = 0;
    virtual void Open() = 0;
    virtual void Close() = 0;
};


// Чтение данных из последовательности Sequence
template <class T>
class SequenceInputStream : public InputStream<T> {
    const Sequence<T>* sequence;
    Ordinal len;
    int pos;
    bool isOpen;
    bool isLazy;

public:
    // Конструктор и деструктор
    explicit SequenceInputStream(const Sequence<T>* seq) : sequence(seq), pos(0), isOpen(false) {
        auto* lazy = dynamic_cast<const LazySequence<T>*>(sequence);
        isLazy = (lazy != nullptr);
        len = isLazy ? lazy->GetOrdinality() : Ordinal(seq->GetLength());
    }

    ~SequenceInputStream() override = default;

    // Декомпозиция
    bool IsEndOfStream() const override {
        if (len.GetOmega() > 0) {
            return false;
        }

        if (!isOpen) {
            return true;
        }

        return pos >= len.GetFiniteValue();
    }

    T Read() override {
        if (!isOpen) {
            throw StreamError("Read error: поток закрыт");
        }

        if (IsEndOfStream()) {
            throw IndexOutOfRange("Read error: конец потока");
        }

        T item = sequence->Get(pos);
        pos++;

        return item;
    }

    int GetPosition() const override {
        return pos;
    }

    bool IsCanSeek() const override {
        return true;
    }

    int Seek(int index) override {
        if (!isOpen) {
            throw StreamError("Seek error: поток закрыт");
        }

        if (index < 0) {
            throw IndexOutOfRange("Seek error: отрицательный индекс");
        }

        if (len.GetOmega() == 0 && index > len.GetFiniteValue()) {
            pos = len.GetFiniteValue();
        } else {
            pos = index;
        }

        return pos;
    }

    bool IsCanGoBack() const override {
        return true;
    }

    // Операции
    void Open() override {
        isOpen = true;
        pos = 0;
    }

    void Close() override {
        isOpen = false;
    }
};


// Посимвольное чтение из файла
class FileInputStream : public InputStream<char> {
    mutable std::ifstream file;
    std::string path;
    int pos;

public:
    // Конструктор и деструктор
    explicit FileInputStream(const std::string& filePath) : path(filePath), pos(0) {
        if (!file.is_open()) {
            file.open(path);
        }
    }

    ~FileInputStream() override {
        if (file.is_open()) {
            file.close();
        }
    }

    // Декомпозиция
    bool IsEndOfStream() const override {
        if (!file.is_open()) {
            return true;
        }

        return file.eof() || file.peek() == EOF;
    }

    char Read() override {
        if (!file.is_open()) {
            throw StreamError("Read error: поток закрыт");
        }

        if (IsEndOfStream()) {
            throw IndexOutOfRange("Read error: конец потока");
        }

        char symbol;
        file.get(symbol);
        pos++;

        return symbol;
    }

    int GetPosition() const override {
        return pos;
    }

    bool IsCanSeek() const override {
        return false;
    }

    int Seek(int) override {
        throw StreamError("Seek error: FileInputStream не поддерживает Seek");
    }

    bool IsCanGoBack() const override {
        return false;
    }

    // Операции
    void Open() override {
        if (!file.is_open()) {
            file.open(path);
        }
    }

    void Close() override {
        if (file.is_open()) {
            file.close();
        }
    }
};


// Посимвольное чтение строк
class StringInputStream : public InputStream<char> {
    std::string data;
    int pos;
    bool isOpen;

public:
    // Конструктор и деструктор
    explicit StringInputStream(const std::string& text) : data(text), pos(0), isOpen(true) {}

    ~StringInputStream() override = default;

    // Декомпозиция
    bool IsEndOfStream() const override {
        if (!isOpen) {
            return true;
        }
        return pos >= static_cast<int>(data.length());
    }

    char Read() override {
        if (!isOpen) {
            throw StreamError("Read error: поток закрыт");
        }

        if (IsEndOfStream()) {
            throw IndexOutOfRange("Read error: конец потока");
        }

        char symbol = data[static_cast<size_t>(pos)];
        pos++;

        return symbol;
    }

    int GetPosition() const override {
        return pos;
    }

    bool IsCanSeek() const override {
        return true;
    }

    int Seek(int index) override {
        if (!isOpen) {
            throw StreamError("Seek error: поток закрыт");
        }

        if (index < 0) {
            throw IndexOutOfRange("Seek error: отрицательный индекс");
        }

        if (index > static_cast<int>(data.length())) {
            pos = static_cast<int>(data.length());
        } else {
            pos = index;
        }

        return pos;
    }

    bool IsCanGoBack() const override {
        return true;
    }

    // Операции
    void Open() override {
        isOpen = true;
        pos = 0;
    }

    void Close() override {
        isOpen = false;
    }
};


// Запись элементов в Sequence
template <class T>
class SequenceOutputStream : public OutputStream<T> {
    Sequence<T>* sequence;
    int pos;
    bool isOpen;
    bool is_owns;

public:
    // Конструктор и деструктор
    explicit SequenceOutputStream(Sequence<T>* seq = nullptr) : isOpen(true) {
        if (seq != nullptr) {
            sequence = seq;
            is_owns = false;
            pos = sequence->GetLength();
        } else {
            sequence = new MutableArraySequence<T>();
            is_owns = true;
            pos = 0;
        }
    }

    ~SequenceOutputStream() override {
        if (is_owns) {
            delete sequence;
        }
    }


    // Декомпозиция
    int GetPosition() const override {
        return pos;
    }

    // Методы для получения последовательности (обычный и с передачей управления)
    Sequence<T>* GetSequence() const {
        return sequence;
    }

    Sequence<T>* TakeSequence() {
        is_owns = false;
        return sequence;
    }

    // Операции
    int Write(T item) override {
        if (!isOpen) {
            throw StreamError("Write error: поток закрыт");
        }

        sequence->Append(item);
        pos++;

        return pos;
    }

    void Open() override {
        isOpen = true;
    }

    void Close() override {
        isOpen = false;
    }
};


// Посимвольная запись данных в файл
class FileOutputStream : public OutputStream<char> {
    std::ofstream file;
    std::string path;
    int pos;
    bool isOpen;
    bool is_append;

public:
    // Конструктор и деструктор
    explicit FileOutputStream(const std::string& filePath, bool append = false)
        : path(filePath), pos(0), isOpen(false), is_append(append) {
        Open();
    }

    ~FileOutputStream() override {
        Close();
    }

    // Декомпозиция
    int GetPosition() const override {
        return pos;
    }

    // Операции
    int Write(char item) override {
        if (!isOpen) {
            throw StreamError("Write error: поток закрыт");
        }

        file.put(item);
        pos++;
        return pos;
    }

    void Open() override {
        if (!file.is_open()) {
            auto mode = std::ios::out;
            if (is_append) {
                mode |= std::ios::app;
            }

            file.open(path, mode);
        }

        if (file.is_open()) {
            isOpen = true;
            auto position = file.tellp();
            pos = position >= 0 ? static_cast<int>(position) : 0;
        }
    }

    void Close() override {
        if (file.is_open()) {
            file.close();
        }
        isOpen = false;
    }
};


// Посимвольная запись строки
class StringOutputStream : public OutputStream<char> {
    std::string buffer;
    int pos;
    bool isOpen;

public:
    // Конструктор и деструктор
    explicit StringOutputStream() : pos(0), isOpen(true) {}

    ~StringOutputStream() override = default;

    // Декомпозиция
    int GetPosition() const override {
        return pos;
    }

    // Метод для возврата полученной строки
    std::string GetString() const {
        return buffer;
    }

    // Операции
    int Write(char item) override {
        if (!isOpen) {
            throw StreamError("Write error: поток закрыт");
        }

        buffer.push_back(item);
        pos++;

        return pos;
    }

    void Open() override {
        isOpen = true;
    }

    void Close() override {
        isOpen = false;
    }
};