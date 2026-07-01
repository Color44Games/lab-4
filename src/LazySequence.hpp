#pragma once

#include "../sequence/Exceptions.hpp"
#include "../sequence/MutableArraySequence.hpp"
#include "../sequence/Sequence.hpp"
#include "Generator.hpp"
#include "Ordinal.hpp"


template <class T>
class LazySequence : public Sequence<T> {
private:
    mutable Generator<T>* generator;
    mutable Sequence<T>* memo;
    Ordinal ordinal_number;

    // Конструктор для создания новых ленивых последовательносте на основе генераторов
    LazySequence(Generator<T>* gen, Ordinal ord) {
        generator = gen;
        memo = new MutableArraySequence<T>();
        ordinal_number = ord;
    }

    // Вычисление до заданного индекса
    void MaterializeTo(int index) const {
        while (memo->GetLength() <= index && generator->HasNext()) {
            memo->Append(generator->GetNext());
        }

        if (memo->GetLength() <= index) {
            throw IndexOutOfRange("Materialize error: индекс больше длины последовательности");
        }
    }

public:
    class Enumerator : public IEnumerator<T> {
    private:
        const LazySequence<T>* seq;
        int currIndex;
        bool started;
        T currentItem;

    public:
        explicit Enumerator(const LazySequence<T>* sequence) : seq(sequence), currIndex(0), started(false) {}

        bool MoveNext() override {
            Ordinal ord = seq->GetOrdinality();

            if (ord.GetOmega() > 0 || currIndex < ord.GetFiniteValue()) {
                currentItem = seq->Get(currIndex);
                currIndex++;
                started = true;

                return true;
            } else {
                started = false;
                return false;
            }
        }

        const T& GetCurrent() const override {
            if (!started) {
                throw IndexOutOfRange("Enumerator error: итератор не запускался");
            }

            return currentItem;
        }

        void Reset() override {
            currIndex = 0;
            started = false;
        }
    };

    class Builder : public ISequenceBuilder<T> {
    private:
        Sequence<T>* seq;

    public:
        Builder() {
            seq = new MutableArraySequence<T>();
        }

        ~Builder() override = default;

        ISequenceBuilder<T>* Append(const T& item) override {
            if (seq) {
                seq->Append(item);
            }
            return this;
        }

        Sequence<T>* Build() override {
            Generator<T>* gen = new OwningSequenceGenerator<T>(seq, 0);
            return new LazySequence<T>(gen, Ordinal(seq->GetLength()));
        }
    };


    // Конструкторы и деструктор
    LazySequence() {
        generator = new EmptyGenerator<T>();
        memo = new MutableArraySequence<T>();
        ordinal_number = Ordinal(0);
    }

    LazySequence(T (*rule)(Sequence<T>*), const Sequence<T>* init_window, Ordinal ord = Ordinal::Omega()) {
        generator = new RecurrentGenerator<T>(rule, init_window, ord);
        memo = new MutableArraySequence<T>();
        ordinal_number = ord;
    }

    LazySequence(const LazySequence<T>& other) {
        generator = other.generator->Copy();
        memo = new MutableArraySequence<T>();
        for (int i = 0; i < other.memo->GetLength(); i++) {
            memo->Append(other.memo->Get(i));
        }
        ordinal_number = other.ordinal_number;
    }

    LazySequence(const T* items, int size) {
        memo = new MutableArraySequence<T>();
        for (int i = 0; i < size; i++) {
            memo->Append(items[i]);
        }
        generator = new EmptyGenerator<T>();
        ordinal_number = Ordinal(size);
    }

    explicit LazySequence(const Sequence<T>* seq) {
        if (auto* lazy = dynamic_cast<const LazySequence<T>*>(seq)) {
            ordinal_number = lazy->ordinal_number;
            generator = lazy->generator->Copy();
            memo = lazy->memo->Copy();
        } else {
            ordinal_number = Ordinal(seq->GetLength());
            generator = new PassiveSequenceGenerator<T>(seq, 0);
            memo = new MutableArraySequence<T>();
        }
    }


    ~LazySequence() override {
        delete generator;
        delete memo;
    }

    // Геттеры для LazySequence
    Ordinal GetOrdinality() const {
        return ordinal_number;
    }
    int GetMaterializedCount() const {
        return memo->GetLength();
    }


    // Реализация методов из Sequence
    ISequenceBuilder<T>* CreateBuilder() const override {
        return new Builder();
    }

    const T& Get(int index) const override {
        if (index < 0) {
            throw IndexOutOfRange("Get error: отрицательный индекс");
        }

        MaterializeTo(index);

        if (index >= memo->GetLength()) {
            throw IndexOutOfRange("Get error: индекс больше длины последовательности");
        }

        return memo->Get(index);
    }

    int GetLength() const override {
        if (ordinal_number.GetOmega() > 0) {
            throw LazySequenceError("GetLength error: невозможно получить длину бесконечной последовательности");
        }

        if (ordinal_number.GetFiniteValue() > 0) {
            MaterializeTo(ordinal_number.GetFiniteValue() - 1);
        }

        return memo->GetLength();
    }

    const T& GetFirst() const override {
        return Get(0);
    }

    const T& GetLast() const override {
        if (ordinal_number.GetOmega() > 0) {
            throw LazySequenceError("GetLast error: бесконечная последовательность");
        }

        int len = ordinal_number.GetFiniteValue();
        if (len == 0) {
            throw IndexOutOfRange("GetLast error: последовательность пуста");
        }

        return Get(len - 1);
    }

    Sequence<T>* GetSubsequence(int start_index, int end_index) const override {
        if (start_index < 0 || end_index < start_index) {
            throw IndexOutOfRange("GetSubsequence error: неправильный индексный диапозон");
        }

        if (ordinal_number.GetOmega() == 0 && end_index >= ordinal_number.GetFiniteValue()) {
            throw IndexOutOfRange("GetSubsequence error: конечный индекс больше длины последовательности");
        }

        MaterializeTo(end_index);
        Sequence<T>* sub = memo->GetSubsequence(start_index, end_index);

        return new LazySequence<T>(sub);
    }

    IEnumerator<T>* GetEnumerator() const override {
        return new Enumerator(this);
    }

    Sequence<T>* CreateEmpty() const override {
        return new LazySequence<T>();
    }

    Sequence<T>* Copy() const override {
        return new LazySequence<T>(*this);
    }

    Sequence<T>* Append(T item) override {
        Generator<T>* new_gen = new AppendGenerator<T>(new PassiveSequenceGenerator<T>(this), item);
        Ordinal new_ord = ordinal_number + Ordinal(1);

        return new LazySequence<T>(new_gen, new_ord);
    }

    Sequence<T>* Prepend(T item) override {
        return InsertAt(item, 0);
    }

    Sequence<T>* InsertAt(T item, int index) override {
        if (index < 0) {
            throw IndexOutOfRange("InsertAt error: отрицательный индекс");
        }

        if (ordinal_number.GetOmega() == 0 && index > ordinal_number.GetFiniteValue()) {
            throw IndexOutOfRange("InsertAt error: индекс за пределами размера");
        }

        Generator<T>* new_gen = new InsertGenerator<T>(new PassiveSequenceGenerator<T>(this, 0), item, index);
        Ordinal new_ord = ordinal_number + Ordinal(1);

        return new LazySequence<T>(new_gen, new_ord);
    }

    Sequence<T>* Concat(const Sequence<T>& other) const override {
        Generator<T>* new_gen = new AppendGenerator<T>(new PassiveSequenceGenerator<T>(this), &other);

        Ordinal other_ord;
        if (auto* lazy_other = dynamic_cast<const LazySequence<T>*>(&other)) {
            other_ord = lazy_other->GetOrdinality();
        } else {
            other_ord = Ordinal(other.GetLength());
        }

        Ordinal new_ord = ordinal_number + other_ord;
        return new LazySequence<T>(new_gen, new_ord);
    }

    const T& operator[](int index) const override {
        return Get(index);
    }

    // Доп метод для LazySequence

    LazySequence<T>* RemoveAt(int index) {
        if (index < 0) throw IndexOutOfRange("RemoveAt error: отрицательный индекс");
        if (ordinal_number.GetOmega() == 0 && index >= ordinal_number.GetFiniteValue()) {
            throw IndexOutOfRange("RemoveAt error: индекс за пределами размера");
        }

        Generator<T>* baseGen = new PassiveSequenceGenerator<T>(this, 0);
        Generator<T>* newGen = baseGen->Remove(index);

        Ordinal newOrd = ordinal_number;
        if (ordinal_number.GetOmega() == 0 && ordinal_number.GetFiniteValue() > 0) {
            newOrd = Ordinal(ordinal_number.GetFiniteValue() - 1);
        }
        return new LazySequence<T>(newGen, newOrd);
    }
};