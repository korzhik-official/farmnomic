#pragma once
#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

// Шаблонный контейнер с динамическим массивом.
// Частичная специализация для указателей намеренно запрещена:
// Storage владеет значениями, а не чужими указателями.
template<class T>
class Storage {
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    void reserve(std::size_t newCapacity) {
        if (newCapacity <= capacity_) return;
        T* next = new T[newCapacity]{};
        for (std::size_t i = 0; i < size_; ++i) next[i] = std::move(data_[i]);
        delete[] data_;
        data_ = next;
        capacity_ = newCapacity;
    }

public:
    Storage() = default;

    Storage(const Storage& other) : size_(other.size_), capacity_(other.capacity_) {
        if (capacity_) {
            data_ = new T[capacity_]{};
            for (std::size_t i = 0; i < size_; ++i) data_[i] = other.data_[i];
        }
    }

    Storage(Storage&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = other.capacity_ = 0;
    }

    Storage& operator=(const Storage& other) {
        if (this == &other) return *this;
        Storage copy(other);
        swap(copy);
        return *this;
    }

    Storage& operator=(Storage&& other) noexcept {
        if (this == &other) return *this;
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.data_ = nullptr;
        other.size_ = other.capacity_ = 0;
        return *this;
    }

    ~Storage() { delete[] data_; }

    void swap(Storage& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    void add(const T& value) {
        if (size_ == capacity_) reserve(capacity_ ? capacity_ * 2 : 4);
        data_[size_++] = value;
    }

    Storage& operator+=(const T& value) { add(value); return *this; }

    bool remove(std::size_t count) {
        if (count > size_) return false;
        size_ -= count;
        return true;
    }

    int totalAmount() const {
        int total = 0;
        for (std::size_t i = 0; i < size_; ++i) {
            const int amount = data_[i].amount();
            if (amount < 0 || amount > std::numeric_limits<int>::max() - total)
                throw std::overflow_error("Количество ресурсов превышает допустимый диапазон");
            total += amount;
        }
        return total;
    }

    int consumeAmount(int requested) {
        if (requested <= 0) return 0;
        int remaining = requested;
        std::size_t i = 0;
        while (i < size_ && remaining > 0) {
            const int consumed = data_[i].consume(remaining);
            remaining -= consumed;
            if (data_[i].amount() == 0) {
                for (std::size_t j = i + 1; j < size_; ++j)
                    data_[j - 1] = std::move(data_[j]);
                --size_;
            } else {
                ++i;
            }
        }
        return requested - remaining;
    }

    std::size_t count() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    const T& operator[](std::size_t index) const {
        if (index >= size_) throw std::out_of_range("Индекс склада вне диапазона");
        return data_[index];
    }
    T& operator[](std::size_t index) {
        if (index >= size_) throw std::out_of_range("Индекс склада вне диапазона");
        return data_[index];
    }
};

// Явная специализация шаблонной функции для char* не требуется игре,
// но демонстрирует безопасное форматирование количества.
template<>
inline void Storage<int>::add(const int& value) {
    if (value < 0) throw std::invalid_argument("Нельзя добавить отрицательное количество");
    if (size_ == capacity_) {
        std::size_t newCapacity = capacity_ ? capacity_ * 2 : 4;
        int* next = new int[newCapacity]{};
        for (std::size_t i = 0; i < size_; ++i) next[i] = data_[i];
        delete[] data_;
        data_ = next;
        capacity_ = newCapacity;
    }
    data_[size_++] = value;
}


// Частичная специализация Storage<T*>.
// Контейнер хранит адреса, но не удаляет объекты, на которые они указывают.
template<class T>
class Storage<T*> {
    T** data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
public:
    Storage() = default;
    Storage(const Storage&) = delete;
    Storage& operator=(const Storage&) = delete;
    ~Storage() { delete[] data_; }

    void add(T* ptr) {
        if (!ptr) throw std::invalid_argument("Нельзя добавить нулевой указатель");
        if (size_ == capacity_) {
            std::size_t nextCapacity = capacity_ ? capacity_ * 2 : 4;
            T** next = new T*[nextCapacity]{};
            for (std::size_t i = 0; i < size_; ++i) next[i] = data_[i];
            delete[] data_;
            data_ = next;
            capacity_ = nextCapacity;
        }
        data_[size_++] = ptr;
    }
    std::size_t count() const noexcept { return size_; }
    T* operator[](std::size_t index) const {
        if (index >= size_) throw std::out_of_range("Индекс склада вне диапазона");
        return data_[index];
    }
};
