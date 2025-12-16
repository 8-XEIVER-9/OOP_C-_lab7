#pragma once
#include <iostream>
#include <fstream>
#include <vector>
#include <memory>
#include <string>
#include <shared_mutex>
#include <mutex>

// Глобальные константы карты
const int MAP_WIDTH = 100;
const int MAP_HEIGHT = 100;

class Bear;
class Werewolf;
class Rogue;

// --- Observer Pattern ---
class IFightObserver {
public:
    virtual void onFight(const std::string& attacker, const std::string& victim, bool win) = 0;
    virtual ~IFightObserver() = default;
};

class TextObserver : public IFightObserver {
public:
    void onFight(const std::string& attacker, const std::string& victim, bool win) override;
};

// --- NPCVisitor ---
class NPCVisitor {
public:
    virtual void visit(Bear& bear) = 0;
    virtual void visit(Werewolf& werewolf) = 0;
    virtual void visit(Rogue& rogue) = 0;
    virtual ~NPCVisitor() = default;
};

// --- NPC Base Class ---
class NPC {
protected:
    std::string name;
    int x, y;
    bool alive = true;
    std::vector<std::shared_ptr<IFightObserver>> observers;
    mutable std::mutex mtx; // Мьютекс для защиты состояния конкретного NPC

public:
    NPC(const std::string& n, int _x, int _y);
    virtual ~NPC() = default;

    virtual void accept(NPCVisitor& visitor) = 0;
    virtual std::string getType() const = 0;

    // Геттеры/Сеттеры
    const std::string& getName() const;
    std::pair<int, int> getPosition() const;
    bool isAlive() const;
    void kill();

    // Логика
    void move(int shift_x, int shift_y, int max_x, int max_y);
    bool isClose(const std::shared_ptr<NPC>& other, size_t distance) const;
    
    // Оповещение
    void notifyFight(const std::shared_ptr<NPC>& defender, bool win);
    
    // Сохранение (для совместимости, хотя в многопоточной версии не используется активно)
    virtual void save(std::ofstream& os);
};

// --- Concrete NPCs ---
class Bear : public NPC {
public:
    Bear(const std::string& n, int x, int y);
    void accept(NPCVisitor& visitor) override;
    std::string getType() const override;
};

class Werewolf : public NPC {
public:
    Werewolf(const std::string& n, int x, int y);
    void accept(NPCVisitor& visitor) override;
    std::string getType() const override;
};

class Rogue : public NPC {
public:
    Rogue(const std::string& n, int x, int y);
    void accept(NPCVisitor& visitor) override;
    std::string getType() const override;
};

// --- Fight Logic Visitor ---
// Проверяет ТОЛЬКО возможность атаки по типу (КНБ)
class FightVisitor : public NPCVisitor {
    std::shared_ptr<NPC> attacker;
    bool fightPossible = false;

public:
    FightVisitor(std::shared_ptr<NPC> att);
    bool canAttack() const;

    void visit(Bear& defender) override;
    void visit(Werewolf& defender) override;
    void visit(Rogue& defender) override;
};

// --- Factory ---
class NPCFactory {
public:
    static std::shared_ptr<NPC> createNPC(const std::string& type, const std::string& name, int x, int y);
};