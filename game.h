#ifndef GAME_H
#define GAME_H

#include "player.h"
#include "enemy.h"
#include "battle.h"
#include "map.h"
#include "input.h"
#include "renderer.h"
#include "sprite.h"
#include <vector>

#ifdef _WIN32
#include <SDL3/SDL.h>
#else
#include <SDL3/SDL.h>
#endif

class Game {
private:
    Player player;
    Map map;
    Renderer renderer;
    Sprite playerSpriteF;  // 上向き (player F.png)
    Sprite playerSpriteB;  // 下向き (player B.png)
    Sprite playerSpriteR;  // 右向き (player R.png)
    Sprite playerSpriteL;  // 左向き (player L.png)
    Sprite playerAttackSprite;  // 攻撃時 (player_attack.png)
    Sprite playerDamageSprite;  // 被ダメ時 (player_damage_red.png 4コマ)
    Sprite playerRecoverySprite;  // 回復薬・魔力薬使用時 (player_recovery.png)
    Direction playerFacingDirection;  // プレイヤーの向き
    float displayPlayerPixelX;        // 描画用の補間されたX（ピクセル）
    float displayPlayerPixelY;        // 描画用の補間されたY（ピクセル）
    
    int currentArea;
    bool debugNoEncounters;           // true=デバッグ用にエンカウントなし
    int battlesWon;
    int stepsSinceLastEncounter;
    bool gameOver;
    bool useGraphics; // グラフィカルモードかどうか
    
    void checkRandomEncounter();
    void handleBattle();
    void displayGameInfo() const;
    void displayGameInfoGraphical(); // constを削除（rendererの非constメソッドを呼ぶため）
    void processMovement(Direction dir);
    Direction processSDLEvents();
    void renderGame(float deltaTime = 0.016f);
    void renderTitleScreen(float fallProgress, float timeSec);
    void renderLoadScreen(int roadWidth, int heroX);  // ロード画面（roadWidth=床の幅、heroX<0で勇者非表示）
    void renderBattleScreen(const Battle& battle, bool drawPlayer = true, int enemyAlpha = 255);  // enemyAlpha で敵のフェード（勝利後用）
    void playAttackAnimation(const Battle& battle);  // 攻撃アニメーション再生
    void playDamageAnimation(const Battle& battle);  // 被ダメアニメーション再生
    void playRecoveryAnimation(const Battle& battle);  // 回復薬・魔力薬使用アニメーション再生
    void playSlashEffect(const Battle& battle);   // 斬撃エフェクトを敵に表示
    void playMagicEffect(const Battle& battle);  // 魔法エフェクトを敵に表示
    void playFlameAnimation(const Battle& battle);  // ドラゴンの炎ブレス表示（effect/flame.png）
    void showLevelUpOnBattleScreen(const Battle& battle, int newLevel);  // レベルアップ時バトル画面に表示
    bool showGameOverScreen();  // ゲームオーバー表示。Enter=true=タイトルへ、QUIT=false=終了
    bool showGameClearScreen(); // ゲームクリア表示（gameclear.png）。Enterでタイトルへ
    void renderGameClearScreen(); // クリア画面を描画するだけ（フェードイン用、present しない）
    void resetForNewGame();     // スタート画面に戻る用（プレイヤー・マップ等リセット）
    void showStatusScreen();  // Iキーでステータス画面表示（レベル、HP、MP、攻撃力、防御力等）
    void showShopScreen();   // ショップ（house2）に入ったときの購入・ベッド休憩画面
    void handleHouse1RandomEvent();  // 家（house1）に入ったときのランダムイベント
    bool showDragonBossConfirmDialog();  // 城でドラゴン挑戦確認「はい」true / 「いいえ」false
    void handleDragonBattle();  // ドラゴンLv10ボス戦
    BattleCommand getBattleCommandFromSDL();        // 1-4キーでコマンド取得
    int getItemChoiceFromSDL(const Battle& battle); // どうぐサブメニュー 0=回復薬, 1=魔力薬, 2=やめる
    
    SDL_Texture* titleTexture;  // タイトル画面用ロゴ（オプション）
    SDL_Texture* battleIconAttack;  // 攻撃アイコン（剣）
    SDL_Texture* battleIconMagic;   // 魔法アイコン
    SDL_Texture* battleIconItem;    // 道具アイコン
    SDL_Texture* battleIconRun;     // 逃げるアイコン
    SDL_Texture* currentEnemyTexture;    // 遭遇した敵の画像（バトル中のみ）
    SDL_Texture* currentEnemyDamageTexture; // 敵の被ダメ時画像（enemysdamage/、赤くした画像）
    Sprite slashEffectSprite;   // 攻撃時エフェクト（effect/slash_effect.png）4x4グリッド
    Sprite flameEffectSprite;  // ドラゴン炎（effect/flame.png）4x4グリッド
    SDL_Texture* magicEffectTexture;  // 魔法エフェクト（5,4,4,3 行レイアウト）
    int magicEffectCellW;
    int magicEffectCellH;
    SDL_Texture* loadScreenRoadTexture; // ロード画面でプレイヤー足元に表示する道（bridge.png）
    SDL_Texture* gameoverTexture;       // ゲームオーバー画面（UI/gameover.png）
    SDL_Texture* gameclearTexture;      // ゲームクリア画面（UI/gameclear.png）
    int dragonsDefeated;                // ドラゴン撃破数（2でゲームクリア）
    bool gameClearShownInBattle;       // 2体目撃破時にバトル内でクリア画面を出したか（二重表示防止）
    std::vector<std::string> battleLog;   // 戦闘ログ（画面右下に表示）
    std::vector<std::string> fieldLog;   // フィールドログ（拾得メッセージ等、右下デバッグ表示用）
    Uint64 playerDamageFlashUntil;  // プレイヤー被ダメ赤点滅の表示終了時刻（0=なし）
    Uint64 enemyDamageFlashUntil;   // 敵被ダメ赤点滅の表示終了時刻（0=なし）
    void loadEnemyTextureForBattle(const std::string& displayName);
    void clearEnemyTexture();
    
public:
    Game();
    ~Game();
    void run();
    void runGraphical(); // グラフィカルモードで実行（タイトル→ゲーム本編）
    void runConsole(); // コンソールモードで実行
};

#endif // GAME_H
