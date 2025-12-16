#include "npc.h"
#include <cmath>
#include <algorithm>
#include <random>

// Глобальный мьютекс для вывода в консоль, чтобы строки не накладывались
std::mutex print_mutex;

// --- Observer ---
void TextObserver::onFight(const std::string& attacker, const std::string& victim, bool win) {
    std::lock_guard<std::mutex> lck(print_mutex);
    if (win) {
        std::cout << "\n[БОЙ]: " << attacker << " убил " << victim << " (атака > защиты)" << std::endl;
    } else {
        // Можно раскомментировать, если нужен спам неудачных атак
        // std::cout << "\n[БОЙ]: " << attacker << " не смог убить " << victim << " (защита сработала)" << std::endl;
    }
}

// --- NPC ---
NPC::NPC(const std::string& n, int _x, int _y) : name(n), x(_x), y(_y) {
    observers.push_back(std::make_shared<TextObserver>());
}

const std::string& NPC::getName() const { return name; }

std::pair<int, int> NPC::getPosition() const {
    std::lock_guard<std::mutex> lck(mtx);
    return {x, y};
}

bool NPC::isAlive() const {
    std::lock_guard<std::mutex> lck(mtx);
    return alive;
}

void NPC::kill() {
    std::lock_guard<std::mutex> lck(mtx);
    alive = false;
}

void NPC::move(int shift_x, int shift_y, int max_x, int max_y) {
    std::lock_guard<std::mutex> lck(mtx);
    if (!alive) return;

    x += shift_x;
    y += shift_y;

    if (x < 0) x = 0;
    if (x > max_x) x = max_x;
    if (y < 0) y = 0;
    if (y > max_y) y = max_y;
}

bool NPC::isClose(const std::shared_ptr<NPC>& other, size_t distance) const {
    // Внимание: здесь мы берем координаты без лока, так как этот метод 
    // вызывается внутри внешнего цикла, где уже есть синхронизация,
    // либо координаты могут быть чуть устаревшими, что допустимо для "симуляции".
    // Но для чистоты возьмем копии.
    auto [mx, my] = this->getPosition();
    auto [ox, oy] = other->getPosition();

    int dx = mx - ox;
    int dy = my - oy;
    return (dx * dx + dy * dy) <= (distance * distance);
}

void NPC::notifyFight(const std::shared_ptr<NPC>& defender, bool win) {
    for (auto& obs : observers) {
        obs->onFight(name + " (" + getType() + ")", defender->getName() + " (" + defender->getType() + ")", win);
    }
}

void NPC::save(std::ofstream& os) {
    os << getType() << " " << name << " " << x << " " << y << std::endl;
}

// --- Concrete Implementation ---
Bear::Bear(const std::string& n, int x, int y) : NPC(n, x, y) {}
void Bear::accept(NPCVisitor& visitor) { visitor.visit(*this); }
std::string Bear::getType() const { return "Bear"; }

Werewolf::Werewolf(const std::string& n, int x, int y) : NPC(n, x, y) {}
void Werewolf::accept(NPCVisitor& visitor) { visitor.visit(*this); }
std::string Werewolf::getType() const { return "Werewolf"; }

Rogue::Rogue(const std::string& n, int x, int y) : NPC(n, x, y) {}
void Rogue::accept(NPCVisitor& visitor) { visitor.visit(*this); }
std::string Rogue::getType() const { return "Rogue"; }

// --- Fight Visitor ---
FightVisitor::FightVisitor(std::shared_ptr<NPC> att) : attacker(att) {}
bool FightVisitor::canAttack() const { return fightPossible; }

// Правила: Разбойник -> Медведь -> Оборотень -> Разбойник
void FightVisitor::visit(Bear& defender) {
    if (attacker->getType() == "Rogue") fightPossible = true;
}
void FightVisitor::visit(Werewolf& defender) {
    if (attacker->getType() == "Bear") fightPossible = true;
}
void FightVisitor::visit(Rogue& defender) {
    if (attacker->getType() == "Werewolf") fightPossible = true;
}

// --- Factory ---
std::shared_ptr<NPC> NPCFactory::createNPC(const std::string& type, const std::string& name, int x, int y) {
    if (type == "Bear") return std::make_shared<Bear>(name, x, y);
    if (type == "Werewolf") return std::make_shared<Werewolf>(name, x, y);
    if (type == "Rogue") return std::make_shared<Rogue>(name, x, y);
    throw std::runtime_error("Unknown NPC type");
}