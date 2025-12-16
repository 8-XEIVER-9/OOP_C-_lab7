#include <gtest/gtest.h>
#include <memory>
#include "npc.h"

// Тест 1: Проверка фабрики
TEST(NPCFactoryTest, ValidCreation) {
    auto bear = NPCFactory::createNPC("Bear", "Misha", 10, 10);
    EXPECT_EQ(bear->getType(), "Bear");
    EXPECT_TRUE(bear->isAlive());
}

// Тест 2: Проверка движения
TEST(NPCTest, MovementBounds) {
    auto npc = NPCFactory::createNPC("Bear", "Misha", 50, 50);
    npc->move(100, 100, 100, 100); // Попытка уйти за границу
    auto [x, y] = npc->getPosition();
    EXPECT_EQ(x, 100);
    EXPECT_EQ(y, 100);
}

// Тест 3: Правила совместимости (Visitor)
// Медведь МОЖЕТ атаковать Оборотня? Да.
TEST(FightRulesTest, BearCanAttackWerewolf) {
    auto bear = std::make_shared<Bear>("Bear", 0, 0);
    auto werewolf = std::make_shared<Werewolf>("Wolf", 0, 0);
    
    FightVisitor v(bear);
    werewolf->accept(v);
    EXPECT_TRUE(v.canAttack()); 
}

// Медведь МОЖЕТ атаковать Разбойника? Нет.
TEST(FightRulesTest, BearCannotAttackRogue) {
    auto bear = std::make_shared<Bear>("Bear", 0, 0);
    auto rogue = std::make_shared<Rogue>("Rogue", 0, 0);
    
    FightVisitor v(bear);
    rogue->accept(v);
    EXPECT_FALSE(v.canAttack()); 
}

// Разбойник МОЖЕТ атаковать Медведя? Да.
TEST(FightRulesTest, RogueCanAttackBear) {
    auto rogue = std::make_shared<Rogue>("Rogue", 0, 0);
    auto bear = std::make_shared<Bear>("Bear", 0, 0);
    
    FightVisitor v(rogue);
    bear->accept(v);
    EXPECT_TRUE(v.canAttack());
}

// Оборотень МОЖЕТ атаковать Разбойника? Да.
TEST(FightRulesTest, WerewolfCanAttackRogue) {
    auto werewolf = std::make_shared<Werewolf>("Wolf", 0, 0);
    auto rogue = std::make_shared<Rogue>("Rogue", 0, 0);
    
    FightVisitor v(werewolf);
    rogue->accept(v);
    EXPECT_TRUE(v.canAttack());
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}