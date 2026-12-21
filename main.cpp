#include "Game.h"
#include <iostream>
#include <limits>
#include <clocale>
#define NOMINMAX
#include <windows.h>

namespace {
    int readInt(const std::string& prompt) {
        int value;
        while (true) {
            std::cout << prompt;
            if (std::cin >> value) return value;
            std::cout << "Ошибка: введите целое число.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}

int main() {

    SetConsoleOutputCP(CP_UTF8); // Устанавливаем вывод в UTF-8
    SetConsoleCP(CP_UTF8);       // Устанавливаем ввод в UTF-8

    setlocale(LC_ALL, "Russian");
    Farm farm;
    std::cout << "====================================\n"
              << "       ЭКОНОМИЧЕСКАЯ ИГРА «ФЕРМА»\n"
              << "====================================\n"
              << "Цель: накопить 10 000 золота за 20 ходов.\n";

    while (!farm.finished()) {
        farm.processTurn();
        farm.show();
        farm.showMarket();

        bool endTurn = false;
        while (!endTurn && !farm.finished()) {
            std::cout << "\nМЕНЮ:\n"
                      << "1. Построить объект\n"
                      << "2. Купить животных\n"
                      << "3. Продать ресурсы\n"
                      << "4. Состояние фермы и рынка\n"
                      << "5. Пропустить ход\n"
                      << "6. Завершить игру\n";
            int choice = readInt("Ваш выбор: ");
            switch (choice) {
                case 1: {
                    std::cout << "1 — пшеничное поле (200), 2 — коровник (400), "
                                 "3 — курятник (300)\n";
                    int kind = readInt("Тип постройки: ");
                    if (farm.build(kind)) std::cout << "Постройка успешно создана.\n";
                    else std::cout << "Не удалось построить: проверьте тип и количество золота.\n";
                    break;
                }
                case 2: {
                    std::cout << "2 — купить коров (150 за штуку), "
                                 "3 — купить куриц (50 за штуку)\n";
                    int kind = readInt("Тип животных: ");
                    int amount = readInt("Количество: ");
                    if (farm.buyAnimals(kind, amount)) std::cout << "Животные куплены.\n";
                    else std::cout << "Покупка невозможна: нужна соответствующая постройка и золото.\n";
                    break;
                }
                case 3: {
                    std::cout << "1 — зерно, 2 — молоко, 3 — яйца\n";
                    int kind = readInt("Что продаём: ");
                    int amount = readInt("Количество: ");
                    ResourceType type = kind == 1 ? ResourceType::Grain
                                      : kind == 2 ? ResourceType::Milk
                                      : ResourceType::Egg;
                    if (kind >= 1 && kind <= 3 && farm.sell(type, amount))
                        std::cout << "Ресурс продан.\n";
                    else std::cout << "Продажа невозможна: проверьте ресурс и количество.\n";
                    break;
                }
                case 4:
                    farm.show();
                    farm.showMarket();
                    break;
                case 5: endTurn = true; break;
                case 6:
                    std::cout << "Игра завершена игроком.\n";
                    return 0;
                default: std::cout << "Неизвестный пункт меню.\n";
            }
        }
    }

    std::cout << "\n========== ИТОГ ИГРЫ ==========\n";
    if (farm.won()) std::cout << "ПОБЕДА! Цель по золоту достигнута.\n";
    else std::cout << "ПОРАЖЕНИЕ. Лимит ходов исчерпан.\n";
    farm.show();
    farm.showEvents();
    return 0;
}
