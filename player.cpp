#include "player.h"
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <ctime>

Player::Player(const std::string& playerName) 
    : name(playerName), title("見習い"), level(1), hp(25), maxHp(25), mp(15), maxMp(15),
      attack(10), defense(2), exp(0), expToNextLevel(10), gold(100), totalBattlesWon(0), recoveryItems(0), manaItems(0), hasLuckyPotionBuff(false) {
}

void Player::takeDamage(int damage) {
    int actualDamage = std::max(1, damage - defense);
    hp = std::max(0, hp - actualDamage);
}

void Player::heal(int amount) {
    hp = std::min(maxHp, hp + amount);
}

void Player::restoreMp(int amount) {
    mp = std::min(maxMp, mp + amount);
}

void Player::addRecoveryItem(int n) {
    if (n > 0) recoveryItems += n;
}

bool Player::useRecoveryItem() {
    if (recoveryItems <= 0) return false;
    recoveryItems--;
    heal(30);
    return true;
}

void Player::addManaItem(int n) {
    if (n > 0) manaItems += n;
}

bool Player::useManaItem() {
    if (manaItems <= 0) return false;
    manaItems--;
    restoreMp(15);  // 魔力薬でMP+15
    return true;
}

void Player::fullRestore() {
    hp = maxHp;
    mp = maxMp;
}

void Player::resetToInitialState() {
    level = 1;
    hp = 25;
    maxHp = 25;
    mp = 15;
    maxMp = 15;
    attack = 10;
    defense = 2;
    exp = 0;
    expToNextLevel = 10;
    gold = 100;
    totalBattlesWon = 0;
    recoveryItems = 0;
    manaItems = 0;
    hasLuckyPotionBuff = false;
    updateTitle();
}

bool Player::useMagic(int mpCost) {
    if (mp >= mpCost) {
        mp -= mpCost;
        return true;
    }
    return false;
}

int Player::magicAttack() {
    // 魔法攻撃のダメージ = 攻撃力 * 2
    return attack * 2;
}

void Player::gainExp(int amount) {
    exp += amount;
    while (exp >= expToNextLevel) {
        levelUp();
    }
}

void Player::updateTitle() {
    if (level >= 20) {
        title = "伝説の";
    } else if (level >= 15) {
        title = "英雄";
    } else if (level >= 10) {
        title = "熟練";
    } else if (level >= 5) {
        title = "戦士";
    } else {
        title = "見習い";
    }
}

void Player::levelUp() {
    level++;
    exp -= expToNextLevel;
    expToNextLevel = level * 15; // 次のレベルまでの必要経験値
    
    int oldMaxHp = maxHp;
    int oldMaxMp = maxMp;
    int oldAttack = attack;
    int oldDefense = defense;
    
    // HPのみ約1/2にナーフ（MP・攻撃・防御は据え置き）
    maxHp += 10 + level;
    maxMp += 5 + level;
    attack += 3 + level;
    defense += 2 + level / 2;
    
    // レベルアップ時にHPとMPを全回復
    hp = maxHp;
    mp = maxMp;
    
    updateTitle();
    sayLevelUpMessage();
    
    std::cout << "\n╔════════════════════════════════════╗" << std::endl;
    std::cout << "║  " << getFullName() << " レベル" << level << "に成長！  ║" << std::endl;
    std::cout << "╚════════════════════════════════════╝" << std::endl;
    std::cout << "HP:   " << oldMaxHp << " → " << maxHp << std::endl;
    std::cout << "MP:   " << oldMaxMp << " → " << maxMp << std::endl;
    std::cout << "攻撃: " << oldAttack << " → " << attack << std::endl;
    std::cout << "守備: " << oldDefense << " → " << defense << std::endl;
    std::cout << std::endl;
}

void Player::gainGold(int amount) {
    gold += amount;
}

bool Player::spendGold(int amount) {
    if (gold >= amount) {
        gold -= amount;
        return true;
    }
    return false;
}

void Player::displayHpBar() const {
    const int barLength = 20;
    int filled = (hp * barLength) / maxHp;
    std::cout << "HP: [";
    for (int i = 0; i < barLength; i++) {
        if (i < filled) {
            std::cout << "█";
        } else {
            std::cout << "░";
        }
    }
    std::cout << "] " << hp << "/" << maxHp;
    
    // HPの状態に応じて色分け（テキストで表現）
    if (hp < maxHp * 0.25) {
        std::cout << " (危険！)";
    } else if (hp < maxHp * 0.5) {
        std::cout << " (注意)";
    }
    std::cout << std::endl;
}

void Player::displayMpBar() const {
    const int barLength = 20;
    int filled = (mp * barLength) / maxMp;
    std::cout << "MP: [";
    for (int i = 0; i < barLength; i++) {
        if (i < filled) {
            std::cout << "█";
        } else {
            std::cout << "░";
        }
    }
    std::cout << "] " << mp << "/" << maxMp << std::endl;
}

void Player::displayStatus() const {
    std::cout << "\n╔═══════════════════════════════════════╗" << std::endl;
    std::cout << "║  " << getFullName() << " のステータス        ║" << std::endl;
    std::cout << "╠═══════════════════════════════════════╣" << std::endl;
    std::cout << "║  レベル: " << level << "                          ║" << std::endl;
    displayHpBar();
    displayMpBar();
    std::cout << "║  攻撃力: " << attack << "                        ║" << std::endl;
    std::cout << "║  守備力: " << defense << "                        ║" << std::endl;
    std::cout << "║  経験値: " << exp << "/" << expToNextLevel << "                    ║" << std::endl;
    std::cout << "║  ゴールド: " << gold << "G                      ║" << std::endl;
    std::cout << "║  勝利数: " << totalBattlesWon << "戦                      ║" << std::endl;
    std::cout << "╚═══════════════════════════════════════╝\n" << std::endl;
}

void Player::displayBattleStatus() const {
    std::cout << getFullName() << " Lv." << level << std::endl;
    displayHpBar();
    displayMpBar();
}

std::string Player::getRandomBattleCry() const {
    std::string cries[] = {
        "いくぞ！", "やるぜ！", "かかってこい！", "覚悟しろ！", 
        "本気だ！", "負けない！", "行く！", "決める！"
    };
    return cries[rand() % (sizeof(cries) / sizeof(cries[0]))];
}

std::string Player::getRandomVictoryMessage() const {
    std::string messages[] = {
        "やったぜ！", "楽勝だ！", "まだまだいける！", "次も頑張る！",
        "強くなった気がする！", "もっと強くなりたい！", "勝利だ！", "完璧！"
    };
    return messages[rand() % (sizeof(messages) / sizeof(messages[0]))];
}

void Player::sayBattleCry() const {
    std::cout << getBattleCryMessage() << std::endl;
}

std::string Player::getBattleCryMessage() const {
    return name + ": 「" + getRandomBattleCry() + "」";
}

std::string Player::getDamageReactionMessage(int damage) const {
    if (damage >= maxHp * 0.3) return name + ": 「うわあああ！」";
    if (damage >= maxHp * 0.15) return name + ": 「痛い！」";
    return name + ": 「くっ...」";
}

std::string Player::getVictoryMessageText() const {
    return name + ": 「" + getRandomVictoryMessage() + "」";
}

void Player::sayVictoryMessage() const {
    std::cout << name << ": 「" << getRandomVictoryMessage() << "」" << std::endl;
}

void Player::sayDamageReaction(int damage) const {
    std::cout << getDamageReactionMessage(damage) << std::endl;
}

void Player::sayLevelUpMessage() const {
    std::string messages[] = {
        "「力がみなぎってくる！」",
        "「もっと強くなれる！」",
        "「この調子だ！」",
        "「成長を感じる！」"
    };
    std::cout << name << ": " << messages[rand() % (sizeof(messages) / sizeof(messages[0]))] << std::endl;
}
