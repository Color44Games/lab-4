#pragma once

#include <functional>

#include "../sequence/Exceptions.hpp"
#include "../sequence/MutableArraySequence.hpp"
#include "../sequence/Sequence.hpp"
#include "Ordinal.hpp"


// Базовый класс
template <class T>
class Generator {
public:
    virtual ~Generator() = default;

    virtual bool HasNext() const = 0;
    virtual T GetNext() = 0;

    virtual Generator<T>* Copy() const = 0;

    // Модификация
    Generator<T>* Append(T item) const;
    Generator<T>* Append(const Sequence<T>* items) const;
    Generator<T>* Insert(T item, int index) const;
    Generator<T>* Insert(const Sequence<T>* items, int index) const;
    Generator<T>* Remove(int index) const;
    Generator<T>* Remove(int index, int count) const;
};


template <class T>
class EmptyGenerator : public Generator<T> {
public:
    bool HasNext() const override {
        return false;
    }

    T GetNext() override {
        throw IndexOutOfRange("EmptyGenerator error: больше нет элементов");
    }

    Generator<T>* Copy() const override {
        return new EmptyGenerator<T>();
    }
};

template <class T>
class RecurrentGenerator : public Generator<T> {
private:
    T (*rule)(Sequence<T>*);
    Sequence<T>* window;
    int windowSize;
    int totalGenerated;
    Ordinal ordLimit;
    int totalYielded;

public:
    // Конструктор и деструктор
    RecurrentGenerator(T (*gen_rule)(Sequence<T>*), const Sequence<T>* init_window,
                       Ordinal ord_limit = Ordinal::Omega())
        : rule(gen_rule), totalGenerated(0), ordLimit(ord_limit), totalYielded(0) {
        this->window = new MutableArraySequence<T>();
        this->windowSize = init_window->GetLength();

        for (int i = 0; i < this->windowSize; i++) {
            this->window->Append(init_window->Get(i));
        }
    }

    ~RecurrentGenerator() override {
        delete window;
    }

    bool HasNext() const override {
        if (this->ordLimit.GetOmega() > 0) {
            return true;
        } else {
            return this->ordLimit.GetFiniteValue() > this->totalGenerated;
        }
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("GetNext error: в генераторе нет элементов");
        }

        if (this->totalYielded < this->windowSize) {
            T next_val = this->window->Get(this->totalYielded);
            this->totalYielded++;
            this->totalGenerated++;

            return next_val;
        }

        T next_val = this->rule(this->window);
        this->totalGenerated++;

        if (this->windowSize != 0) {
            Sequence<T>* new_window = this->window->GetSubsequence(1, this->windowSize - 1);

            delete window;
            this->window = new_window;
            this->window->Append(next_val);
        }

        return next_val;
    }

    Generator<T>* Copy() const override {
        auto* copy = new RecurrentGenerator<T>(this->rule, this->window, this->ordLimit);

        copy->totalGenerated = this->totalGenerated;
        copy->totalYielded = this->totalYielded;

        return copy;
    }
};

template <class T>
class PassiveSequenceGenerator : public Generator<T> {
private:
    const Sequence<T>* sourceSeq;
    int currIndex;

public:
    // Конструктор и деструктор
    PassiveSequenceGenerator(const Sequence<T>* source_seq, int start_index = 0)
        : sourceSeq(source_seq), currIndex(start_index) {}

    ~PassiveSequenceGenerator() override = default;

    bool HasNext() const override {
        return this->currIndex < this->sourceSeq->GetLength();
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("GetNext error: больше нет элементов");
        }

        T next_val = sourceSeq->Get(this->currIndex);
        this->currIndex++;

        return next_val;
    }

    Generator<T>* Copy() const override {
        return new PassiveSequenceGenerator<T>(this->sourceSeq, this->currIndex);
    }
};

template <class T>
class OwningSequenceGenerator : public Generator<T> {
private:
    Sequence<T>* sourceSeq;
    int currIndex;

public:
    // Конструктор и деструктор
    OwningSequenceGenerator(Sequence<T>* source_seq, int start_index = 0)
        : sourceSeq(source_seq), currIndex(start_index) {}

    ~OwningSequenceGenerator() override {
        delete sourceSeq;
    }

    bool HasNext() const override {
        return this->currIndex < this->sourceSeq->GetLength();
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("GetNext error: больше нет элементов");
        }

        T next_val = sourceSeq->Get(this->currIndex);
        this->currIndex++;

        return next_val;
    }

    Generator<T>* Copy() const override {
        return new OwningSequenceGenerator<T>(this->sourceSeq->Copy(), this->currIndex);
    }
};

// Генераторы-модификаторы
template <class T>
class AppendGenerator : public Generator<T> {
private:
    Generator<T>* baseGen;
    const Sequence<T>* items;
    const T item;
    bool is_appended;
    int seqIndex;

    // Конструктор для Copy()
    AppendGenerator(Generator<T>* base_gen, const Sequence<T>* append_items, const T append_item, bool appended,
                    int seq_idx)
        : baseGen(base_gen), items(append_items), item(append_item), is_appended(appended), seqIndex(seq_idx) {}

public:
    // Конструкторы и деструктор
    AppendGenerator(Generator<T>* base_gen, const Sequence<T>* append_items)
        : baseGen(base_gen), items(append_items), item(T()), is_appended(false), seqIndex(0) {}

    AppendGenerator(Generator<T>* base_gen, const T append_item)
        : baseGen(base_gen), items(nullptr), item(append_item), is_appended(false), seqIndex(0) {}

    ~AppendGenerator() override {
        delete baseGen;
    }

    bool HasNext() const override {
        if (this->baseGen->HasNext()) {
            return true;
        }

        if (this->items != nullptr) {
            return this->seqIndex < this->items->GetLength();
        } else {
            return !(this->is_appended);
        }
    }

    T GetNext() override {
        if (this->baseGen->HasNext()) {
            return this->baseGen->GetNext();
        }

        if (this->items == nullptr) {
            if (!(this->is_appended)) {
                this->is_appended = true;
                return this->item;
            } else {
                throw IndexOutOfRange("GetNext error: больше нет элементов");
            }

        } else {
            if (this->seqIndex < this->items->GetLength()) {
                T next_val = this->items->Get(this->seqIndex);
                this->seqIndex++;

                return next_val;
            } else {
                throw IndexOutOfRange("GetNext error: больше нет элементов");
            }
        }
    }

    Generator<T>* Copy() const override {
        return new AppendGenerator<T>(this->baseGen->Copy(), this->items, this->item, this->is_appended,
                                      this->seqIndex);
    }
};

template <class T>
class InsertGenerator : public Generator<T> {
private:
    Generator<T>* baseGen;
    const Sequence<T>* items;
    const T item;
    bool is_inserted;
    int seqIndex;
    int targetIndex;
    int currIndex;

    // Конструктор для Copy()
    InsertGenerator(Generator<T>* base_gen, const Sequence<T>* insert_items, const T insert_item, bool is_inserted,
                    int seq_idx, int target_idx, int curr_idx)
        : baseGen(base_gen),
          items(insert_items),
          item(insert_item),
          is_inserted(is_inserted),
          seqIndex(seq_idx),
          targetIndex(target_idx),
          currIndex(curr_idx) {}

public:
    // Конструкторы и деструктор
    InsertGenerator(Generator<T>* base_gen, const Sequence<T>* insert_items, int index = 0)
        : baseGen(base_gen),
          items(insert_items),
          item(T()),
          is_inserted(false),
          seqIndex(0),
          targetIndex(index),
          currIndex(0) {}

    InsertGenerator(Generator<T>* base_gen, const T insert_item, int index = 0)
        : baseGen(base_gen),
          items(nullptr),
          item(insert_item),
          is_inserted(false),
          seqIndex(0),
          targetIndex(index),
          currIndex(0) {}

    ~InsertGenerator() override {
        delete baseGen;
    }

    bool HasNext() const override {
        if (this->baseGen->HasNext()) {
            return true;
        }

        if (this->items != nullptr) {
            return this->seqIndex < this->items->GetLength();
        } else {
            return !(this->is_inserted);
        }
    }

    T GetNext() override {
        if (this->currIndex < this->targetIndex && this->baseGen->HasNext()) {
            this->currIndex++;
            return this->baseGen->GetNext();
        }

        if (this->items == nullptr) {
            if (!(this->is_inserted)) {
                this->is_inserted = true;
                return this->item;
            }
        } else {
            if (this->seqIndex < this->items->GetLength()) {
                T next_val = this->items->Get(this->seqIndex);
                this->seqIndex++;
                return next_val;
            }
        }

        if (this->baseGen->HasNext()) {
            this->currIndex++;
            return this->baseGen->GetNext();
        } else {
            throw IndexOutOfRange("GetNext error: больше нет элементов");
        }
    }

    Generator<T>* Copy() const override {
        return new InsertGenerator<T>(this->baseGen->Copy(), this->items, this->item, this->is_inserted, this->seqIndex,
                                      this->targetIndex, this->currIndex);
    }
};

template <class T>
class RemoveGenerator : public Generator<T> {
private:
    Generator<T>* baseGen;
    int targetIndex;
    int count;
    int currIndex;

    // Вспомогательный метод для перехода через удаляемый диапазон
    void Skip() {
        while (this->currIndex >= this->targetIndex && this->currIndex < this->targetIndex + this->count &&
               this->baseGen->HasNext()) {
            this->baseGen->GetNext();
            this->currIndex++;
        }
    }

    // Конструктор для Copy()
    RemoveGenerator(Generator<T>* base_gen, int target_idx, int cnt, int curr_idx)
        : baseGen(base_gen), targetIndex(target_idx), count(cnt), currIndex(curr_idx) {}

public:
    // Конструктор и деструктор
    RemoveGenerator(Generator<T>* base_gen, int index, int count = 1)
        : baseGen(base_gen), targetIndex(index), count(count), currIndex(0) {
        Skip();  // Проверка на случай удаления первых элементов потока
    }

    ~RemoveGenerator() override {
        delete baseGen;
    }

    bool HasNext() const override {
        return this->baseGen->HasNext();
    }

    T GetNext() override {
        if (this->baseGen->HasNext()) {
            T next_val = this->baseGen->GetNext();
            this->currIndex++;

            // Сразу после добавления элемента проверка на то, нужно ли пропустить следующие
            Skip();

            return next_val;
        } else {
            throw IndexOutOfRange("GetNext error: больше нет элементов");
        }
    }

    Generator<T>* Copy() const override {
        return new RemoveGenerator<T>(this->baseGen->Copy(), this->targetIndex, this->count, this->currIndex);
    }
};

// Реализация модификаций
template <class T>
Generator<T>* Generator<T>::Append(T item) const {
    return new AppendGenerator<T>(this->Copy(), item);
}

template <class T>
Generator<T>* Generator<T>::Append(const Sequence<T>* items) const {
    return new AppendGenerator<T>(this->Copy(), items);
}

template <class T>
Generator<T>* Generator<T>::Insert(T item, int index) const {
    return new InsertGenerator<T>(this->Copy(), item, index);
}

template <class T>
Generator<T>* Generator<T>::Insert(const Sequence<T>* items, int index) const {
    return new InsertGenerator<T>(this->Copy(), items, index);
}

template <class T>
Generator<T>* Generator<T>::Remove(int index) const {
    return new RemoveGenerator<T>(this->Copy(), index);
}

template <class T>
Generator<T>* Generator<T>::Remove(int index, int count) const {
    return new RemoveGenerator<T>(this->Copy(), index, count);
}