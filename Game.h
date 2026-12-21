#pragma once
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <valarray>
#include "Storage.h"

class Farm;

enum class ResourceType { Grain = 0, Milk = 1, Egg = 2 };

class Resource {
protected:
    int amount_;
public:
    explicit Resource(int amount = 1) : amount_(amount) {}
    virtual ~Resource() = default;
    int amount() const noexcept { return amount_; }
    int consume(int requested) noexcept {
        if (requested <= 0) return 0;
        const int consumed = std::min(amount_, requested);
        amount_ -= consumed;
        return consumed;
    }
    virtual double unitPrice() const = 0;
    virtual std::string name() const = 0;
    virtual ResourceType type() const = 0;
};

class Grain final : public Resource {
public:
    using Resource::Resource;
    double unitPrice() const override { return 10.0; }
    std::string name() const override { return "Зерно"; }
    ResourceType type() const override { return ResourceType::Grain; }
};
class Milk final : public Resource {
public:
    using Resource::Resource;
    double unitPrice() const override { return 40.0; }
    std::string name() const override { return "Молоко"; }
    ResourceType type() const override { return ResourceType::Milk; }
};
class Egg final : public Resource {
public:
    using Resource::Resource;
    double unitPrice() const override { return 25.0; }
    std::string name() const override { return "Яйца"; }
    ResourceType type() const override { return ResourceType::Egg; }
};

// Пример множественного наследования и виртуальной базы:
// объекты зданий одновременно являются производителями и покупаемыми объектами.
class Purchasable {
public:
    virtual ~Purchasable() = default;
    virtual int purchasePrice() const = 0;
};
class BuildingTag {
public:
    virtual ~BuildingTag() = default;
    virtual std::string buildingKind() const = 0;
};
class Producer : public virtual Purchasable, public virtual BuildingTag {
protected:
    std::string title_;
public:
    static int activeCount_;
    explicit Producer(std::string title) : title_(std::move(title)) { ++activeCount_; }
    Producer(const Producer& other) : title_(other.title_) { ++activeCount_; }
    Producer& operator=(const Producer& other) {
        if (this != &other) title_ = other.title_;
        return *this;
    }
    virtual ~Producer() { --activeCount_; }
    static int activeCount() noexcept { return activeCount_; }
    virtual void work(Farm& farm) = 0;
    virtual void show() const = 0;
    virtual Producer* clone() const = 0;
    virtual int animalCount() const { return 0; }
    std::string buildingKind() const override { return title_; }
};

class WheatField final : public Producer {
public:
    WheatField() : Producer("Пшеничное поле") {}
    void work(Farm& farm) override;
    void show() const override;
    Producer* clone() const override { return new WheatField(*this); }
    int purchasePrice() const override { return 200; }
};
class CowShed final : public Producer {
    int cows_ = 0;
public:
    explicit CowShed(int cows = 0) : Producer("Коровник"), cows_(cows) {}
    void work(Farm& farm) override;
    void show() const override;
    Producer* clone() const override { return new CowShed(*this); }
    int animalCount() const override { return cows_; }
    int purchasePrice() const override { return 400; }
    bool buyAnimal(int amount);
};
class ChickenCoop final : public Producer {
    int chickens_ = 0;
public:
    explicit ChickenCoop(int chickens = 0) : Producer("Курятник"), chickens_(chickens) {}
    void work(Farm& farm) override;
    void show() const override;
    Producer* clone() const override { return new ChickenCoop(*this); }
    int animalCount() const override { return chickens_; }
    int purchasePrice() const override { return 300; }
    bool buyAnimal(int amount);
};

// Очередь как связный список (используется для журнала событий).
template<class T>
class EventQueue {
    struct Node {
        T value;
        Node* next;
        explicit Node(const T& v) : value(v), next(nullptr) {}
    };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
public:
    EventQueue() = default;
    EventQueue(const EventQueue&) = delete;
    EventQueue& operator=(const EventQueue&) = delete;
    ~EventQueue() { while (head_) { Node* old = head_; head_ = head_->next; delete old; } }
    void push(const T& value) {
        Node* node = new Node(value);
        if (tail_) tail_->next = node; else head_ = node;
        tail_ = node;
    }
    bool pop(T& result) {
        if (!head_) return false;
        Node* old = head_;
        result = old->value;
        head_ = head_->next;
        if (!head_) tail_ = nullptr;
        delete old;
        return true;
    }
    bool empty() const noexcept { return head_ == nullptr; }
};

class Market : protected EventQueue<std::string> {
    double prices_[3] = {10.0, 40.0, 25.0};
    int soldLastTurn_[3] = {0, 0, 0};
    std::valarray<double> history_[3];
    int historySize_ = 0;
public:
    Market();
    Market(const Market& other);
    Market& operator=(const Market& other);
    double price(ResourceType type) const;
    double sell(ResourceType type, int amount);
    void updatePrices();
    void show() const;
    void showRecentMarketEvent() {
        std::string message;
        if (pop(message)) std::cout << "Рынок: " << message << '\n';
    }
};

class Farm : private EventQueue<std::string> {
    Producer** producers_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
    Storage<Grain> grain_;
    Storage<Milk> milk_;
    Storage<Egg> eggs_;
    Market market_;
    double gold_ = 500.0;
    int turn_ = 0;
    int maxTurns_ = 20;
    int targetGold_ = 10000;

    void reserve(std::size_t capacity);
public:
    Farm() = default;
    Farm(const Farm& other);
    Farm& operator=(const Farm& other);
    ~Farm();

    bool build(int kind);
    bool buyAnimals(int kind, int amount);
    void processTurn();
    bool sell(ResourceType type, int amount);
    void addGrain(int amount) { if (amount > 0) grain_.add(Grain(amount)); }
    void addMilk(int amount) { if (amount > 0) milk_.add(Milk(amount)); }
    void addEggs(int amount) { if (amount > 0) eggs_.add(Egg(amount)); }
    int consumeGrain(int requested);
    void show() const;
    void showMarket() const { market_.show(); }
    void log(const std::string& message) { push(message); }
    void showEvents();
    bool finished() const { return gold_ >= targetGold_ || turn_ >= maxTurns_; }
    bool won() const { return gold_ >= targetGold_; }
    double gold() const { return gold_; }
    int turn() const { return turn_; }
    int available(ResourceType type) const;
};
