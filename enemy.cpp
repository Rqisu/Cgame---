#include "enemy.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <algorithm>

Enemy::Enemy(const std::string& enemyName, int enemyLevel) 
    : name(enemyName), displayName(""), level(enemyLevel) {
    maxHp = 30 + level * 10 + (rand() % (level * 5));
    hp = maxHp;
    attack = 5 + level * 2 + (rand() % level);
    defense = 2 + level + (rand() % (level / 2 + 1));
    expReward = level * 10 + (rand() % (level * 5));
    goldReward = level * 5 + (rand() % (level * 3));
}

Enemy::Enemy(const std::string& enemyName, const std::string& displayNameForUI, int enemyLevel)
    : name(enemyName), displayName(displayNameForUI), level(enemyLevel) {
    maxHp = 30 + level * 10 + (rand() % (level * 5));
    hp = maxHp;
    attack = 5 + level * 2 + (rand() % level);
    defense = 2 + level + (rand() % (level / 2 + 1));
    expReward = level * 10 + (rand() % (level * 5));
    goldReward = level * 5 + (rand() % (level * 3));
}

Enemy::Enemy(const std::string& enemyName, const std::string& displayNameForUI, int enemyLevel, int customMaxHp, int customAttack, int customDefense)
    : name(enemyName), displayName(displayNameForUI), level(enemyLevel) {
    maxHp = customMaxHp;
    hp = maxHp;
    attack = customAttack;
    defense = customDefense;
    expReward = level * 15 + (rand() % (level * 8));
    goldReward = level * 10 + (rand() % (level * 5));
}

void Enemy::takeDamage(int damage) {
    int actualDamage = std::max(1, damage - defense);
    hp = std::max(0, hp - actualDamage);
}

int Enemy::calculateDamage(int playerAttack) const {
    int baseDamage = attack;
    int variance = attack / 4; // ダメージのばらつき
    int damage = baseDamage + (rand() % (variance * 2 + 1)) - variance;
    return std::max(1, damage);
}

void Enemy::displayBattleStatus() const {
    std::cout << name << " Lv." << level << "  HP:" << hp << "/" << maxHp << std::endl;
}

Enemy Enemy::createRandomEnemy(int areaLevel, int playerLevel) {
    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        seeded = true;
    }
    
    // 画像が存在する敵のみ（番号詰め: 0～4、オークはなし）
    std::string enemyNames[] = {
        "スライム", "弓スケルトン", "ゴブリン", "鎧スケルトン", "キングゴブリン"
    };
    std::string displayNames[] = {
        "Slime", "Yumi Skeleton", "Goblin", "Armored Skeleton", "King Goblin"
    };
    
    int maxIndex;
    if (playerLevel < 2) {
        maxIndex = 0;   // Lv1はスライムのみ
    } else if (playerLevel < 4) {
        maxIndex = 2;   // + 弓スケルトン(1), ゴブリン(2)
    } else {
        maxIndex = 4;   // + 鎧スケルトン(3), キングゴブリン(4)
    }
    int nameIndex = rand() % (maxIndex + 1);
    
    int actualLevel = areaLevel + (rand() % 3) - 1;
    if (nameIndex == 1 || nameIndex == 2) {
        actualLevel = std::max(2, actualLevel);
    } else if (nameIndex == 3 || nameIndex == 4) {
        actualLevel = std::max(4, actualLevel);
    } else {
        actualLevel = std::max(1, actualLevel);
    }
    // 最初の戦闘（勇者Lv1）では敵もLv1のみ
    if (playerLevel < 2)
        actualLevel = 1;

    return Enemy(enemyNames[nameIndex], displayNames[nameIndex], actualLevel);
}
