#ifndef ENEMY_H
#define ENEMY_H

#include <string>

class Enemy {
private:
    std::string name;       // 日本語名（コンソール用）
    std::string displayName; // 表示用（バトルUIで描画する英名）
    int level;
    int hp;
    int maxHp;
    int attack;
    int defense;
    int expReward;
    int goldReward;

public:
    Enemy(const std::string& enemyName, int enemyLevel);
    Enemy(const std::string& enemyName, const std::string& displayNameForUI, int enemyLevel);
    // ボス用：レベル＋HP・攻撃・守備を直接指定（経験値・ゴールドはレベルから計算）
    Enemy(const std::string& enemyName, const std::string& displayNameForUI, int enemyLevel, int customMaxHp, int customAttack, int customDefense);
    
    // ゲッター
    std::string getName() const { return name; }
    std::string getDisplayName() const { return displayName.empty() ? name : displayName; }
    int getLevel() const { return level; }
    int getHp() const { return hp; }
    int getMaxHp() const { return maxHp; }
    int getAttack() const { return attack; }
    int getDefense() const { return defense; }
    int getExpReward() const { return expReward; }
    int getGoldReward() const { return goldReward; }
    
    // バトル関連
    void takeDamage(int damage);
    bool isAlive() const { return hp > 0; }
    int calculateDamage(int playerAttack) const; // プレイヤーの攻撃力からダメージを計算
    
    // 表示
    void displayBattleStatus() const;
    
    // 敵の種類を生成（areaLevel=エリア、playerLevel=勇者レベルで出現可能な敵を制限）
    static Enemy createRandomEnemy(int areaLevel, int playerLevel);
};

#endif // ENEMY_H
