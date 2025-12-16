#include "npc.h"
#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <queue>
#include <atomic>
#include <chrono>
#include <random>

extern std::mutex print_mutex;

// Структура события боя
struct FightEvent {
    std::shared_ptr<NPC> attacker;
    std::shared_ptr<NPC> defender;
};

class Dungeon {
    std::vector<std::shared_ptr<NPC>> npcs;
    std::shared_mutex npcMutex; // shared_lock для чтения (печать), unique_lock для изменения списка/движения

    std::queue<FightEvent> fightQueue;
    std::mutex queueMutex; // Защита очереди боев

    std::atomic<bool> running{true}; // Флаг работы потоков

public:
    // Инициализация 50 случайными NPC
    void init() {
        std::srand(std::time(nullptr));
        std::vector<std::string> names = {"Bob", "Mike", "Alex", "John", "Lara", "Kate"};
        std::vector<std::string> types = {"Bear", "Werewolf", "Rogue"};

        for (int i = 0; i < 50; ++i) {
            std::string t = types[std::rand() % 3];
            std::string n = names[std::rand() % names.size()] + "_" + std::to_string(i);
            int x = std::rand() % MAP_WIDTH;
            int y = std::rand() % MAP_HEIGHT;
            npcs.push_back(NPCFactory::createNPC(t, n, x, y));
        }
    }

    // --- Поток передвижения ---
    void movementThread() {
        while (running) {
            {
                // Используем unique_lock, так как мы меняем координаты
                // В идеале можно использовать shared для поиска и локальный для изменения, 
                // но для простоты блокируем список.
                std::shared_lock<std::shared_mutex> lock(npcMutex); 
                
                for (auto& npc : npcs) {
                    if (npc->isAlive()) {
                        int shiftX = (std::rand() % 21) - 10; // -10..10
                        int shiftY = (std::rand() % 21) - 10;
                        npc->move(shiftX, shiftY, MAP_WIDTH, MAP_HEIGHT);
                    }
                }

                // Проверка на близость для боя
                for (auto& attacker : npcs) {
                    for (auto& defender : npcs) {
                        if (attacker != defender && attacker->isAlive() && defender->isAlive()) {
                            if (attacker->isClose(defender, 10)) { // Дистанция убийства 10
                                std::lock_guard<std::mutex> qLock(queueMutex);
                                fightQueue.push({attacker, defender});
                            }
                        }
                    }
                }
            }
            // Небольшая задержка, чтобы не грузить CPU
            std::this_thread::sleep_for(std::chrono::milliseconds(50)); 
        }
    }

    // --- Поток боев ---
    void fightThread() {
        while (running) {
            FightEvent event;
            bool hasEvent = false;
            
            {
                std::lock_guard<std::mutex> qLock(queueMutex);
                if (!fightQueue.empty()) {
                    event = fightQueue.front();
                    fightQueue.pop();
                    hasEvent = true;
                }
            }

            if (hasEvent) {
                if (event.attacker->isAlive() && event.defender->isAlive()) {
                    // 1. Проверяем совместимость типов (Visitor)
                    FightVisitor visitor(event.attacker);
                    event.defender->accept(visitor);

                    if (visitor.canAttack()) {
                        // 2. Бросаем кубики
                        int attackStr = (std::rand() % 6) + 1;
                        int defenseStr = (std::rand() % 6) + 1;

                        if (attackStr > defenseStr) {
                            event.defender->kill();
                            event.attacker->notifyFight(event.defender, true);
                        } else {
                            // Неудачная атака
                            event.attacker->notifyFight(event.defender, false);
                        }
                    }
                }
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
    }

    // --- Поток печати (в Main) ---
    void printMap() {
        // Очистка экрана (условно)
        // std::cout << "\033[2J\033[1;1H"; 
        
        std::shared_lock<std::shared_mutex> lock(npcMutex); // Читательская блокировка
        
        // Рисуем простую карту
        std::vector<std::string> map(20, std::string(20, '.')); // Скалируем 100x100 в 20x20
        
        int aliveCount = 0;
        for (const auto& npc : npcs) {
            if (npc->isAlive()) {
                aliveCount++;
                auto [x, y] = npc->getPosition();
                int mx = x / 5; // Масштабирование
                int my = y / 5;
                if (mx >= 20) mx = 19;
                if (my >= 20) my = 19;

                char symb = '?';
                if (npc->getType() == "Bear") symb = 'B';
                else if (npc->getType() == "Werewolf") symb = 'W';
                else if (npc->getType() == "Rogue") symb = 'R';
                
                map[my][mx] = symb;
            }
        }

        {
            std::lock_guard<std::mutex> pLock(print_mutex);
            std::cout << "\n--- MAP (Survivors: " << aliveCount << ") ---\n";
            for (const auto& row : map) {
                std::cout << row << "\n";
            }
        }
    }

    void stop() {
        running = false;
    }

    void printSurvivors() {
        std::lock_guard<std::mutex> pLock(print_mutex);
        std::cout << "\n--- ВЫЖИВШИЕ ---\n";
        for (const auto& npc : npcs) {
            if (npc->isAlive()) {
                std::cout << npc->getName() << " (" << npc->getType() << ")\n";
            }
        }
    }
};

int main() {
    Dungeon dungeon;
    dungeon.init();

    // Запуск потоков
    std::thread mover(&Dungeon::movementThread, &dungeon);
    std::thread fighter(&Dungeon::fightThread, &dungeon);

    // Основной цикл (30 секунд)
    auto start = std::chrono::steady_clock::now();
    while (true) {
        dungeon.printMap();
        std::this_thread::sleep_for(std::chrono::seconds(1));

        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - start).count() >= 30) {
            break;
        }
    }

    dungeon.stop();
    mover.join();
    fighter.join();

    dungeon.printSurvivors();

    return 0;
}