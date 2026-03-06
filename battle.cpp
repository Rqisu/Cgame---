#include "battle.h"
#include <iostream>
#include <limits>
#include <string>
#include <cstdlib>
#include <ctime>

void Battle::setLogSink(std::function<void(const std::string&)> sink) {
    logSink = std::move(sink);
}

void Battle::setBeforeEnemyTurnCallback(std::function<void()> cb) {
    beforeEnemyTurnCallback = std::move(cb);
}

void Battle::setOnEnemyDamagedCallback(std::function<void()> cb) {
    onEnemyDamagedCallback = std::move(cb);
}

void Battle::battleLog(const std::string& msg) {
    if (logSink) logSink(msg);
    else std::cout << msg << std::endl;
}

Battle::Battle(Player& p, const Enemy& e) 
    : player(p), enemy(e), battleEnded(false), playerWon(false), logSink(nullptr), beforeEnemyTurnCallback(), onEnemyDamagedCallback() {
    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        seeded = true;
    }
}

void Battle::displayBattleMenu() const {
    std::cout << "\n---------- コマンド ----------" << std::endl;
    std::cout << "1. たたかう" << std::endl;
    std::cout << "2. まほう (MP:10消費)" << std::endl;
    std::cout << "3. どうぐ (HP回復)" << std::endl;
    std::cout << "4. にげる" << std::endl;
    std::cout << "----------------------------" << std::endl;
}

BattleCommand Battle::getPlayerCommand() const {
    int choice;
    std::cout << "コマンドを選択してください (1-4): ";
    
    while (!(std::cin >> choice) || choice < 1 || choice > 4) {
        std::cout << "無効な入力です。1から4の数字を入力してください: ";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    
    return static_cast<BattleCommand>(choice);
}

void Battle::processCommand(BattleCommand command) {
    switch (command) {
        case BattleCommand::ATTACK: {
            battleLog(player.getBattleCryMessage());
            int damage = player.getAttack() + (rand() % (player.getAttack() / 4 + 1));
            int critChance = static_cast<int>(5.0f * player.getCritRateMultiplier());
            if (rand() % 100 < critChance) {
                damage = static_cast<int>(damage * 1.5 + 0.5);
                battleLog("\x01クリティカル発生！！");
            }
            enemy.takeDamage(damage);
            if (onEnemyDamagedCallback) onEnemyDamagedCallback();
            battleLog(">>> " + player.getFullName() + "の攻撃！");
            battleLog(">>> " + enemy.getName() + "に" + std::to_string(damage) + "のダメージ！");
            break;
        }
        
        case BattleCommand::MAGIC: {
            const int magicCost = 10;
            if (player.useMagic(magicCost)) {
                battleLog(player.getName() + ": 「メラ！」");
                int damage = player.magicAttack() + (rand() % (player.getAttack() / 2 + 1));
                int critChance = static_cast<int>(5.0f * player.getCritRateMultiplier());
                if (rand() % 100 < critChance) {
                    damage = static_cast<int>(damage * 1.5 + 0.5);
                    battleLog("\x01クリティカル発生！！");
                }
                enemy.takeDamage(damage);
                if (onEnemyDamagedCallback) onEnemyDamagedCallback();
                battleLog(">>> まほうが" + enemy.getName() + "に命中！");
                battleLog(">>> " + std::to_string(damage) + "のダメージ！");
            } else {
                battleLog(player.getName() + ": 「MPが足りない...」");
            }
            break;
        }
        
        case BattleCommand::ITEM: {
            if (player.useRecoveryItem()) {
                battleLog(player.getName() + ": 「回復薬を使う！」");
                battleLog(">>> HPが30回復した！");
            } else {
                battleLog(player.getName() + ": 「回復薬を持っていない...」");
            }
            break;
        }
        
        case BattleCommand::ITEM_RECOVERY: {
            if (player.useRecoveryItem()) {
                battleLog(player.getName() + ": 「回復薬を使う！」");
                battleLog(">>> HPが30回復した！");
            } else {
                battleLog(player.getName() + ": 「回復薬を持っていない...」");
            }
            break;
        }
        
        case BattleCommand::ITEM_MANA: {
            if (player.useManaItem()) {
                battleLog(player.getName() + ": 「魔力薬を使う！」");
                battleLog(">>> MPが15回復した！");
            } else {
                battleLog(player.getName() + ": 「魔力薬を持っていない...」");
            }
            break;
        }
        
        case BattleCommand::RUN: {
            int escapeChance = 50 + (player.getLevel() * 5);
            if (rand() % 100 < escapeChance) {
                battleLog(player.getName() + "は逃げ出した！");
                battleEnded = true;
                playerWon = false;
            } else {
                battleLog("逃げ切れなかった！");
            }
            break;
        }
    }
}

void Battle::playerTurn() {
    displayBattleMenu();
    BattleCommand command = getPlayerCommand();
    processCommand(command);
}

void Battle::executeTurn(BattleCommand command) {
    processCommand(command);
    checkBattleEnd();
    if (battleEnded) return;
    if (beforeEnemyTurnCallback) beforeEnemyTurnCallback();
    enemyTurn();
    checkBattleEnd();
}

void Battle::enemyTurn() {
    if (battleEnded || !enemy.isAlive()) return;
    
    int damage = enemy.calculateDamage(player.getAttack());
    battleLog("<<< " + enemy.getName() + "の攻撃！");
    player.takeDamage(damage);
    battleLog("<<< " + player.getName() + "は" + std::to_string(damage) + "のダメージを受けた！");
    battleLog(player.getDamageReactionMessage(damage));
}

void Battle::checkBattleEnd() {
    if (!enemy.isAlive()) {
        battleEnded = true;
        playerWon = true;
        battleLog(enemy.getName() + "をたおした！");
        battleLog(player.getVictoryMessageText());
        battleLog("経験値 " + std::to_string(enemy.getExpReward()) + " を獲得！");
        battleLog(std::to_string(enemy.getGoldReward()) + "G を獲得！");
        player.gainExp(enemy.getExpReward());
        player.gainGold(enemy.getGoldReward());
        player.incrementBattlesWon();
    } else if (!player.isAlive()) {
        battleEnded = true;
        playerWon = false;
        battleLog(player.getName() + "は力尽きた...");
    }
}

bool Battle::execute() {
    std::cout << "\n╔════════════════════════════════════╗" << std::endl;
    std::cout << "║          バトル開始！              ║" << std::endl;
    std::cout << "╚════════════════════════════════════╝" << std::endl;
    std::cout << "\n>>> " << enemy.getName() << "があらわれた！" << std::endl;
    player.sayBattleCry();
    
    while (!battleEnded) {
        std::cout << "\n--------------------------------" << std::endl;
        player.displayBattleStatus();
        enemy.displayBattleStatus();
        std::cout << "--------------------------------" << std::endl;
        
        // プレイヤーのターン
        playerTurn();
        checkBattleEnd();
        if (battleEnded) break;
        
        // 敵のターン
        enemyTurn();
        checkBattleEnd();
    }
    
    std::cout << "\n========== バトル終了 ==========\n" << std::endl;
    return playerWon;
}
