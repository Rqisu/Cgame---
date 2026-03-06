#ifndef PLAYER_H
#define PLAYER_H

#include <string>

class Player {
private:
    std::string name;
    std::string title;  // 称号
    int level;
    int hp;
    int maxHp;
    int mp;
    int maxMp;
    int attack;
    int defense;
    int exp;
    int expToNextLevel;
    int gold;
    int totalBattlesWon;  // 総勝利数
    int recoveryItems;   // 回復薬の所持数（マップで拾得・バトルどうぐで消費）
    int manaItems;       // 魔力薬の所持数（MP回復）
    bool hasLuckyPotionBuff;  // ラッキーポーション効果（クリティカル率1.2倍）
    
    void updateTitle();  // レベルに応じて称号を更新
    std::string getRandomBattleCry() const;  // ランダムな戦闘の掛け声
    std::string getRandomVictoryMessage() const;  // ランダムな勝利メッセージ

public:
    Player(const std::string& playerName = "勇者");
    
    // ゲッター・セッター
    std::string getName() const { return name; }
    void setName(const std::string& newName) { name = newName; }
    int getLevel() const { return level; }
    int getHp() const { return hp; }
    int getMaxHp() const { return maxHp; }
    int getMp() const { return mp; }
    int getMaxMp() const { return maxMp; }
    int getAttack() const { return attack; }
    int getDefense() const { return defense; }
    int getExp() const { return exp; }
    int getExpToNextLevel() const { return expToNextLevel; }
    int getGold() const { return gold; }
    int getRecoveryItemCount() const { return recoveryItems; }
    void addRecoveryItem(int n = 1);
    bool useRecoveryItem();  // 1個消費してHP回復。持っていればtrue
    int getManaItemCount() const { return manaItems; }
    void addManaItem(int n = 1);
    bool useManaItem();  // 1個消費してMP回復。持っていればtrue
    
    // バトル関連
    void takeDamage(int damage);
    void heal(int amount);
    void restoreMp(int amount);
    void fullRestore(); // HPとMPを全回復
    void resetToInitialState(); // ゲームオーバー後スタートに戻る用（Lv1・初期ステータスに戻す）
    bool isAlive() const { return hp > 0; }
    
    // 魔法
    bool useMagic(int mpCost);
    int magicAttack(); // 魔法攻撃のダメージを返す
    
    // 経験値とレベルアップ
    void gainExp(int amount);
    void levelUp();
    
    // ゴールド
    void gainGold(int amount);
    bool spendGold(int amount);
    
    // 表示
    void displayStatus() const;
    void displayBattleStatus() const;
    void displayHpBar() const;  // HPバーを表示
    void displayMpBar() const;  // MPバーを表示
    
    // キャラクター表現
    void sayBattleCry() const;
    void sayVictoryMessage() const;
    void sayDamageReaction(int damage) const;
    std::string getBattleCryMessage() const;   // 戦闘ログ用
    std::string getDamageReactionMessage(int damage) const;
    std::string getVictoryMessageText() const;
    void sayLevelUpMessage() const;
    std::string getFullName() const { return title + " " + name; }
    
    // バトル統計
    void incrementBattlesWon() { totalBattlesWon++; }
    int getTotalBattlesWon() const { return totalBattlesWon; }
    
    // ラッキーポーション（クリティカル率1.2倍）
    float getCritRateMultiplier() const { return hasLuckyPotionBuff ? 1.2f : 1.0f; }
    void setLuckyPotionBuff() { hasLuckyPotionBuff = true; }
    bool hasLuckyPotionBuffActive() const { return hasLuckyPotionBuff; }
};

#endif // PLAYER_H
