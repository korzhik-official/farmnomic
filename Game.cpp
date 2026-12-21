#include "Game.h"
#include <algorithm>
#include <iomanip>
#include <limits>

#define NOMINMAX
#include <windows.h>
int Producer::activeCount_ = 0;

Market::Market() {
    for (int i = 0; i < 3; ++i) history_[i] = std::valarray<double>(prices_[i], 1);
}
Market::Market(const Market& other)
    : historySize_(other.historySize_) {
    for (int i = 0; i < 3; ++i) {
        prices_[i] = other.prices_[i];
        soldLastTurn_[i] = other.soldLastTurn_[i];
        history_[i] = other.history_[i];
    }
}
Market& Market::operator=(const Market& other) {
    if (this == &other) return *this;
    for (int i = 0; i < 3; ++i) {
        prices_[i] = other.prices_[i];
        soldLastTurn_[i] = other.soldLastTurn_[i];
        history_[i] = other.history_[i];
    }
    historySize_ = other.historySize_;
    return *this;
}
double Market::price(ResourceType type) const { return prices_[static_cast<int>(type)]; }

double Market::sell(ResourceType type, int amount) {
    if (amount <= 0) return 0.0;
    const int i = static_cast<int>(type);
    soldLastTurn_[i] += amount;
    return prices_[i] * amount;
}
void Market::updatePrices() {
    for (int i = 0; i < 3; ++i) {
        // Чем больше продано за ход, тем сильнее снижается цена.
        prices_[i] *= std::max(0.70, 1.0 - soldLastTurn_[i] * 0.005);
        prices_[i] = std::max(prices_[i], i == 0 ? 2.0 : 5.0);
        std::valarray<double> next(history_[i].size() + 1);
        for (std::size_t j = 0; j < history_[i].size(); ++j) next[j] = history_[i][j];
        next[history_[i].size()] = prices_[i];
        history_[i] = next;
        push(std::string("Цена ресурса ") + std::to_string(i + 1) +
             " обновлена: " + std::to_string(prices_[i]));
        soldLastTurn_[i] = 0;
    }
    ++historySize_;
}
void Market::show() const {
    std::cout << "\n--- РЫНОК ---\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Зерно: " << prices_[0] << " | Молоко: " << prices_[1]
              << " | Яйца: " << prices_[2] << " золота за единицу\n";
}

void WheatField::work(Farm& farm) { farm.addGrain(5); }
void WheatField::show() const { std::cout << "- Пшеничное поле (урожай: 5 зерна/ход)\n"; }
void CowShed::show() const { std::cout << "- Коровник (коров: " << cows_ << ")\n"; }
void ChickenCoop::show() const { std::cout << "- Курятник (куриц: " << chickens_ << ")\n"; }

bool CowShed::buyAnimal(int amount) {
    if (amount <= 0 || amount > 1000 - cows_) return false;
    cows_ += amount; return true;
}
bool ChickenCoop::buyAnimal(int amount) {
    if (amount <= 0 || amount > 1000 - chickens_) return false;
    chickens_ += amount; return true;
}
void CowShed::work(Farm& farm) {
    if (cows_ == 0) return;
    const int fed = std::min(cows_, farm.available(ResourceType::Grain) / 2);
    farm.consumeGrain(fed * 2);
    farm.addMilk(fed * 2);
}
void ChickenCoop::work(Farm& farm) {
    if (chickens_ == 0) return;
    const int fed = std::min(chickens_, farm.available(ResourceType::Grain));
    farm.consumeGrain(fed);
    farm.addEggs(fed);
}

void Farm::reserve(std::size_t capacity) {
    if (capacity <= capacity_) return;
    Producer** next = new Producer*[capacity]{};
    for (std::size_t i = 0; i < size_; ++i) next[i] = producers_[i];
    delete[] producers_;
    producers_ = next;
    capacity_ = capacity;
}
Farm::Farm(const Farm& other)
    : grain_(other.grain_), milk_(other.milk_), eggs_(other.eggs_),
      market_(other.market_), gold_(other.gold_), turn_(other.turn_),
      maxTurns_(other.maxTurns_), targetGold_(other.targetGold_) {
    reserve(other.size_);
    try {
        for (; size_ < other.size_; ++size_) producers_[size_] = other.producers_[size_]->clone();
    } catch (...) {
        for (std::size_t i = 0; i < size_; ++i) delete producers_[i];
        delete[] producers_;
        producers_ = nullptr;
        throw;
    }
}
Farm& Farm::operator=(const Farm& other) {
    if (this == &other) return *this;
    Farm copy(other);
    std::swap(producers_, copy.producers_);
    std::swap(size_, copy.size_);
    std::swap(capacity_, copy.capacity_);
    grain_ = copy.grain_; milk_ = copy.milk_; eggs_ = copy.eggs_;
    market_ = copy.market_;
    gold_ = copy.gold_; turn_ = copy.turn_;
    maxTurns_ = copy.maxTurns_; targetGold_ = copy.targetGold_;
    return *this;
}
Farm::~Farm() {
    for (std::size_t i = 0; i < size_; ++i) delete producers_[i];
    delete[] producers_;
}
bool Farm::build(int kind) {
    int cost = kind == 1 ? 200 : kind == 2 ? 400 : kind == 3 ? 300 : -1;
    if (cost < 0 || gold_ < cost) return false;
    Producer* p = kind == 1 ? static_cast<Producer*>(new WheatField)
                 : kind == 2 ? static_cast<Producer*>(new CowShed)
                             : static_cast<Producer*>(new ChickenCoop);
    try {
        if (size_ == capacity_) reserve(capacity_ ? capacity_ * 2 : 4);
        producers_[size_++] = p;
    } catch (...) { delete p; throw; }
    gold_ -= cost;
    log("Построен новый объект фермы.");
    return true;
}
bool Farm::buyAnimals(int kind, int amount) {
    if (amount <= 0) return false;
    const int unitCost = kind == 2 ? 150 : kind == 3 ? 50 : -1;
    if (unitCost < 0 || amount > gold_ / unitCost) return false;
    for (std::size_t i = 0; i < size_; ++i) {
        if (kind == 2) {
            if (auto* cow = dynamic_cast<CowShed*>(producers_[i])) {
                if (cow->buyAnimal(amount)) { gold_ -= amount * unitCost; return true; }
            }
        } else {
            if (auto* coop = dynamic_cast<ChickenCoop*>(producers_[i])) {
                if (coop->buyAnimal(amount)) { gold_ -= amount * unitCost; return true; }
            }
        }
    }
    return false;
}
void Farm::processTurn() {
    for (std::size_t i = 0; i < size_; ++i) producers_[i]->work(*this);
    market_.updatePrices();
    ++turn_;
}
int Farm::consumeGrain(int requested) {
    return grain_.consumeAmount(requested);
}
int Farm::available(ResourceType type) const {
    switch (type) {
        case ResourceType::Grain: return grain_.totalAmount();
        case ResourceType::Milk: return milk_.totalAmount();
        case ResourceType::Egg: return eggs_.totalAmount();
    }
    return 0;
}
bool Farm::sell(ResourceType type, int amount) {
    if (amount <= 0 || available(type) < amount) return false;
    switch (type) {
        case ResourceType::Grain: grain_.consumeAmount(amount); break;
        case ResourceType::Milk: milk_.consumeAmount(amount); break;
        case ResourceType::Egg: eggs_.consumeAmount(amount); break;
    }
    const double income = market_.sell(type, amount);
    gold_ += income;
    log("Продажа ресурсов: +" + std::to_string(income) + " золота.");
    return true;
}
void Farm::show() const {

    SetConsoleOutputCP(CP_UTF8); // Устанавливаем вывод в UTF-8
    SetConsoleCP(CP_UTF8);       // Устанавливаем ввод в UTF-8

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n========== ФЕРМА ==========\n"
              << "Ход: " << turn_ << "/" << maxTurns_ << "\n"
              << "Золото: " << gold_ << " / " << targetGold_ << "\n"
              << "Склад: зерно " << available(ResourceType::Grain)
              << ", молоко " << available(ResourceType::Milk)
              << ", яйца " << available(ResourceType::Egg) << "\n"
              << "Постройки:\n";
    if (!size_) std::cout << "- Пока нет построек\n";
    for (std::size_t i = 0; i < size_; ++i) producers_[i]->show();
}
void Farm::showEvents() {
    std::string event;
    std::cout << "\n--- ЖУРНАЛ СОБЫТИЙ ---\n";
    while (pop(event)) std::cout << event << '\n';
}
