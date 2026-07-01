#pragma once

#include "../sequence/Exceptions.hpp"

class Ordinal {
private:
    int omega;        // Число бесконечностей
    int finiteValue;  // Конечный остаток

public:
    // Конструкторы
    Ordinal() : omega(0), finiteValue(0) {}
    explicit Ordinal(int finite_value) : omega(0), finiteValue(finite_value) {
        if (finite_value < 0) {
            throw OrdinalError("Ordinal error: элементы ординала не могут иметь отрицательное значение");
        }
    }
    Ordinal(int omega_value, int finite_value) : omega(omega_value), finiteValue(finite_value) {
        if (finite_value < 0 || omega_value < 0) {
            throw OrdinalError("Ordinal error: элементы ординала не могут иметь отрицательное значение");
        }
    }

    // Метод для получения
    static Ordinal Omega() {
        return Ordinal(1, 0);
    }

    // Геттеры
    int GetOmega() const {
        return this->omega;
    }

    int GetFiniteValue() const {
        return this->finiteValue;
    }

    // Операторы для сравнения
    bool operator==(const Ordinal& other) const {
        return this->omega == other.omega && this->finiteValue == other.finiteValue;
    }

    bool operator!=(const Ordinal& other) const {
        return !(*this == other);
    }

    bool operator>(const Ordinal& other) const {
        if (this->omega == other.omega) {
            return (this->finiteValue > other.finiteValue);
        } else {
            return (this->omega > other.omega);
        }
    }

    bool operator<(const Ordinal& other) const {
        return other > *this;
    }

    bool operator>=(const Ordinal& other) const {
        return !(*this < other);
    }

    bool operator<=(const Ordinal& other) const {
        return !(*this > other);
    }

    // Операторы сложения и вычитания

    // Так как при сложении вида <конечное_число> + омега конечная часть поглощается, то при сложении двух ординалов,
    // у каждого из которых есть ненулевая омега, конечная часть первого ординала поглотится.
    // Например (1w + 10) + (3w + 2) = 4w + 2
    Ordinal operator+(const Ordinal& other) const {
        if (other.omega == 0) {
            return Ordinal(this->omega, this->finiteValue + other.finiteValue);
        } else {
            return Ordinal(this->omega + other.omega, other.finiteValue);
        }
    }

    // Вычитание, как обратная операция к сложению (a - b = c <=> b + c = a => c.finiteValue = a.finiteValue)
    Ordinal operator-(const Ordinal& other) const {
        if (other > *this) {
            throw OrdinalError("operator- error: нельзя вычесть ординал, больший нынешнего");
        }

        if (this->omega == other.omega) {
            return Ordinal(0, this->finiteValue - other.finiteValue);
        } else {
            return Ordinal(this->omega - other.omega, this->finiteValue);
        }
    }

    // Оператор умножения
    Ordinal operator*(const Ordinal& other) const {
        if ((this->omega == 0 && this->finiteValue == 0) || (other.omega == 0 && other.finiteValue == 0)) {
            return Ordinal(0, 0);
        }

        // Правый ординал конечен
        if (other.omega == 0) {
            // Левый ординал конечен => обычное умножение двух чисел
            if (this->omega == 0) {
                return Ordinal(0, this->finiteValue * other.finiteValue);
            }
            // Левый ординал бесконечен => (aw + b1) * b2 = (a * b2)w + b1
            else {
                return Ordinal(this->omega * other.finiteValue, this->finiteValue);
            }
        }
        // Правый ординал бесконечен
        else {
            // Левый ординал конечен => b2 * (aw + b1) => aw + b2 * b1
            if (this->omega == 0) {
                return Ordinal(other.omega, this->finiteValue * other.finiteValue);
            }
            // Левый ординал бесконечен =>
            else {
                throw OrdinalError("operator* error: операция дает w ** 2 или больше");
            }
        }
    }

    // Операторы с присваиванием
    Ordinal& operator+=(const Ordinal& other) {
        *this = *this + other;
        return *this;
    }

    Ordinal& operator-=(const Ordinal& other) {
        *this = *this - other;
        return *this;
    }

    Ordinal& operator*=(const Ordinal& other) {
        *this = *this * other;
        return *this;
    }
};