#ifndef BATTLE_H
#define BATTLE_H

#include "player.h"
#include "enemy.h"
#include <functional>
#include <string>

enum class BattleCommand {
    ATTACK = 1,
    MAGIC = 2,
    ITEM = 3,
    RUN = 4,
    ITEM_RECOVERY = 5,  // どうぐサブメニュー：回復薬
    ITEM_MANA = 6       // どうぐサブメニュー：魔力薬
};

class Battle {
public:
    Battle(Player& p, const Enemy& e);
    
    bool execute(); // コンソール用：バトルを実行し、プレイヤーが勝利したかどうかを返す
    
    // グラフィカル用（メインウィンドウ内バトル）
    const Enemy& getEnemy() const { return enemy; }
    bool isBattleEnded() const { return battleEnded; }
    bool getPlayerWon() const { return playerWon; }
    void executeTurn(BattleCommand command); // コマンドを1回実行（プレイヤー→敵ターン→終了判定）
    void setLogSink(std::function<void(const std::string&)> sink); // 戦闘ログを画面表示用に送る（未設定ならcout）
    void setBeforeEnemyTurnCallback(std::function<void()> cb); // 敵ターン直前に呼ぶ（例：ドラゴンの炎アニメ）
    void setOnEnemyDamagedCallback(std::function<void()> cb);   // 敵がダメージを受けた直後に呼ぶ（赤点滅用）

private:
    Player& player;
    Enemy enemy;
    bool battleEnded;
    bool playerWon;
    std::function<void(const std::string&)> logSink;
    std::function<void()> beforeEnemyTurnCallback;
    std::function<void()> onEnemyDamagedCallback;
    
    void playerTurn();  // コンソール用：メニュー表示→入力→processCommand
    void displayBattleMenu() const;
    BattleCommand getPlayerCommand() const;
    void enemyTurn();
    void processCommand(BattleCommand command);
    void checkBattleEnd();
    void battleLog(const std::string& msg); // logSinkがあればそこへ、なければcout
};

#endif // BATTLE_H
