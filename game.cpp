#include "game.h"
#include "text_renderer.h"
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>
#include <vector>
#include <cstring>
#include <algorithm>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

// debugNoEncounters=true のときはデバッグ用でランダムエンカウントしない
Game::Game() : renderer(1280, 720, 32), currentArea(1), battlesWon(0), stepsSinceLastEncounter(0), gameOver(false), useGraphics(false), playerFacingDirection(Direction::DOWN), displayPlayerPixelX(0), displayPlayerPixelY(0), debugNoEncounters(false), titleTexture(nullptr), battleIconAttack(nullptr), battleIconMagic(nullptr), battleIconItem(nullptr), battleIconRun(nullptr), currentEnemyTexture(nullptr), currentEnemyDamageTexture(nullptr), loadScreenRoadTexture(nullptr), gameoverTexture(nullptr), gameclearTexture(nullptr), dragonsDefeated(0), gameClearShownInBattle(false), magicEffectTexture(nullptr), magicEffectCellW(0), magicEffectCellH(0), playerDamageFlashUntil(0), enemyDamageFlashUntil(0) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

Game::~Game() {
    if (titleTexture) { SDL_DestroyTexture(titleTexture); titleTexture = nullptr; }
    if (battleIconAttack) { SDL_DestroyTexture(battleIconAttack); battleIconAttack = nullptr; }
    if (battleIconMagic) { SDL_DestroyTexture(battleIconMagic); battleIconMagic = nullptr; }
    if (battleIconItem) { SDL_DestroyTexture(battleIconItem); battleIconItem = nullptr; }
    if (battleIconRun) { SDL_DestroyTexture(battleIconRun); battleIconRun = nullptr; }
    clearEnemyTexture();
    if (loadScreenRoadTexture) { SDL_DestroyTexture(loadScreenRoadTexture); loadScreenRoadTexture = nullptr; }
    if (gameoverTexture) { SDL_DestroyTexture(gameoverTexture); gameoverTexture = nullptr; }
    if (gameclearTexture) { SDL_DestroyTexture(gameclearTexture); gameclearTexture = nullptr; }
    if (magicEffectTexture) { SDL_DestroyTexture(magicEffectTexture); magicEffectTexture = nullptr; }
    TextRenderer::shutdown();
}

void Game::loadEnemyTextureForBattle(const std::string& displayName) {
    clearEnemyTexture();
    std::string base = displayName;
    for (size_t i = 0; i < base.size(); i++) {
        if (base[i] == ' ') base[i] = '_';
        else if (base[i] >= 'A' && base[i] <= 'Z') base[i] = base[i] - 'A' + 'a';
    }
    std::string fileName = "enemy_" + base + ".png";
    std::string damageFileName = base + "_damage.png";  // 敵の名前_damage.png で統一
    std::vector<std::string> enemyBases = { "asset/characters/enemys/", "../../asset/characters/enemys/" };
    std::vector<std::string> damageBases = { "asset/characters/enemysdamage/", "../../asset/characters/enemysdamage/" };
    for (const std::string& dir : enemyBases) {
        currentEnemyTexture = renderer.loadTexture(dir + fileName);
        if (currentEnemyTexture) {
            for (const std::string& dmgDir : damageBases) {
                currentEnemyDamageTexture = renderer.loadTexture(dmgDir + damageFileName);
                if (currentEnemyDamageTexture) break;
            }
            return;
        }
    }
}

void Game::clearEnemyTexture() {
    if (currentEnemyTexture) {
        SDL_DestroyTexture(currentEnemyTexture);
        currentEnemyTexture = nullptr;
    }
    if (currentEnemyDamageTexture) {
        SDL_DestroyTexture(currentEnemyDamageTexture);
        currentEnemyDamageTexture = nullptr;
    }
}

void Game::checkRandomEncounter() {
    if (debugNoEncounters) return;  // デバッグ用：エンカウントなし
    // 移動回数が増えるほどエンカウント確率が上がる（やや控えめ＝アイテムを拾って使う余裕を）
    stepsSinceLastEncounter++;
    int baseChance = 2;   // 基本確率2%
    int encounterChance = baseChance + stepsSinceLastEncounter;  // 1歩ごとに+1%
    
    if (encounterChance > 35) encounterChance = 35;  // 最大35%
    
    if (rand() % 100 < encounterChance) {
        handleBattle();
        stepsSinceLastEncounter = 0;  // エンカウント後はリセット
    }
}

void Game::handleBattle() {
    Enemy enemy = Enemy::createRandomEnemy(currentArea, player.getLevel());
    Battle battle(player, enemy);
    
    if (useGraphics) {
        // メインウィンドウ内でバトル（FF風）。戦闘ログは画面右下に表示（デバッグログはcoutに出さない）
        loadEnemyTextureForBattle(battle.getEnemy().getDisplayName());
        battleLog.clear();
        battleLog.push_back(">>> " + battle.getEnemy().getName() + "があらわれた！");
        battleLog.push_back(player.getBattleCryMessage());
        battle.setLogSink([this](const std::string& msg) { battleLog.push_back(msg); });
        battle.setBeforeEnemyTurnCallback([this, &battle]() {
            if (battle.getEnemy().getDisplayName() == "Dragon") playFlameAnimation(battle);
        });
        battle.setOnEnemyDamagedCallback([this]() { enemyDamageFlashUntil = SDL_GetTicks() + 350; });
        while (!battle.isBattleEnded()) {
            renderBattleScreen(battle);
            renderer.present();
            BattleCommand cmd = getBattleCommandFromSDL();
            int hpBefore = player.getHp();
            if (cmd == BattleCommand::ATTACK) {
                playAttackAnimation(battle);
                playSlashEffect(battle);
                battle.executeTurn(BattleCommand::ATTACK);
            } else if (cmd == BattleCommand::MAGIC) {
                const int magicCost = 10;
                if (player.getMp() >= magicCost)
                    playMagicEffect(battle);
                battle.executeTurn(BattleCommand::MAGIC);
            } else if (cmd == BattleCommand::ITEM) {
                int itemChoice = getItemChoiceFromSDL(battle);
                if (itemChoice == 2)
                    continue;  // やめる → ターン消費せずコマンド選択に戻る
                playRecoveryAnimation(battle);  // 回復薬・魔力薬使用の4コマアニメ
                if (itemChoice == 0)
                    battle.executeTurn(BattleCommand::ITEM_RECOVERY);
                else
                    battle.executeTurn(BattleCommand::ITEM_MANA);
            } else {
                battle.executeTurn(BattleCommand::RUN);
            }
            if (player.getHp() < hpBefore)
                playDamageAnimation(battle);
        }
        if (battle.getPlayerWon()) {
            battleLog.push_back("");
            battleLog.push_back(">>> [ Enterでマップに戻る ]");
            const float fadeDuration = 0.9f;
            Uint64 fadeStart = SDL_GetTicks();
            while ((SDL_GetTicks() - fadeStart) / 1000.0f < fadeDuration) {
                float t = (SDL_GetTicks() - fadeStart) / 1000.0f / fadeDuration;
                if (t > 1.0f) t = 1.0f;
                int alpha = 255 - static_cast<int>(t * 255);
                if (alpha < 0) alpha = 0;
                renderBattleScreen(battle, true, alpha);
                renderer.present();
                SDL_Delay(16);
            }
            bool waitForEnter = true;
            while (waitForEnter) {
                renderBattleScreen(battle, true, 0);
                renderer.present();
                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_EVENT_QUIT) { gameOver = true; waitForEnter = false; break; }
                    if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                        if (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER) { waitForEnter = false; break; }
                    }
                }
                SDL_Delay(16);
            }
            battlesWon++;
            if (battlesWon % 5 == 0) {
                currentArea++;
                std::cout << "\n*** 新しいエリア " << currentArea << " に到達！ ***" << std::endl;
                fieldLog.push_back("*** 新しいエリア " + std::to_string(currentArea) + " に到達！ ***");
            }
        } else if (!player.isAlive()) {
            std::cout << "\n*** ゲームオーバー ***" << std::endl;
            fieldLog.push_back("*** ゲームオーバー ***");
            gameOver = true;
        }
        clearEnemyTexture();
        return;
    }
    
    if (battle.execute()) {
        battlesWon++;
        if (battlesWon % 5 == 0) {
            currentArea++;
            std::cout << "\n*** 新しいエリア " << currentArea << " に到達！ ***" << std::endl;
            std::cout << "より強力な敵が現れるようになった！" << std::endl;
            Input::waitForAnyKey();
        }
    } else {
        if (!player.isAlive()) {
            std::cout << "\n*** ゲームオーバー ***" << std::endl;
            std::cout << "最終エリア: " << currentArea << std::endl;
            std::cout << "勝利したバトル数: " << battlesWon << std::endl;
            gameOver = true;
        }
    }
}

void Game::displayGameInfo() const {
    std::cout << "\n========================================" << std::endl;
    std::cout << "  エリア: " << currentArea << "  |  勝利: " << battlesWon << "戦" << std::endl;
    std::cout << "========================================" << std::endl;
    player.displayBattleStatus();
    std::cout << "\n操作: [WASD/矢印キー]移動  [I]ステータス  [Q]終了" << std::endl;
    std::cout << "========================================" << std::endl;
}

void Game::processMovement(Direction dir) {
    int dx = 0, dy = 0;
    
    switch (dir) {
        case Direction::UP:
            dy = -1;
            break;
        case Direction::DOWN:
            dy = 1;
            break;
        case Direction::LEFT:
            dx = -1;
            break;
        case Direction::RIGHT:
            dx = 1;
            break;
        default:
            return;
    }
    
    if (map.movePlayer(dx, dy)) {
        // 移動した向きをプレイヤーの向きとして保存（F=上, B=下, R=右, L=左）
        playerFacingDirection = dir;
        int px = map.getPlayerX(), py = map.getPlayerY();
        if (map.hasItemAt(px, py)) {
            MapItemType it = map.getItemTypeAt(px, py);
            map.removeItemAt(px, py);
            if (it == MapItemType::RECOVERY) {
                player.addRecoveryItem(1);
                std::cout << ">>> 回復薬を拾った！" << std::endl;
                if (useGraphics) fieldLog.push_back(">>> 回復薬を拾った！");
            } else if (it == MapItemType::MANA) {
                player.addManaItem(1);
                std::cout << ">>> 魔力薬を拾った！" << std::endl;
                if (useGraphics) fieldLog.push_back(">>> 魔力薬を拾った！");
            } else if (it == MapItemType::RESEARCH_BOOK) {
                const int expAmount = 15;
                player.gainExp(expAmount);
                std::cout << ">>> 研究の書を読んだ！経験値+" << expAmount << std::endl;
                if (useGraphics) fieldLog.push_back(">>> 研究の書を読んだ！経験値+" + std::to_string(expAmount));
            }
        }
        // 城に触れた場合：ドラゴンボス戦（Lv10未満は確認ダイアログ、Lv10以上は即戦闘）
        if (useGraphics && map.getTile(px, py) == TileType::BOSS_CASTLE) {
            if (player.getLevel() < 10) {
                if (showDragonBossConfirmDialog())
                    handleDragonBattle();
            } else {
                handleDragonBattle();
            }
        } else if (useGraphics && map.getTile(px, py) == TileType::SHOP) {
            showShopScreen();
        } else if (useGraphics && map.getTile(px, py) == TileType::HOUSE) {
            handleHouse1RandomEvent();
        } else {
            checkRandomEncounter();
        }
    }
}

void Game::run() {
    // グラフィカルモードで実行
    runGraphical();
}

void Game::runGraphical() {
    // SDL3の初期化
    if (!renderer.initialize()) {
#ifdef _WIN32
        AllocConsole();
        SetConsoleOutputCP(65001);
        SetConsoleCP(65001);
        FILE* f;
        freopen_s(&f, "CONOUT$", "w", stdout);
        freopen_s(&f, "CONOUT$", "w", stderr);
#endif
        std::cerr << "SDL3の初期化に失敗しました。コンソールモードで続行します。" << std::endl;
        useGraphics = false;
        runConsole();
        return;
    }
    
    useGraphics = true;
#ifdef _WIN32
    FreeConsole();  // コンソールを解放してゲームウィンドウのみに（終了時に両方落ちる）
#endif
    TextRenderer::init(renderer.getSDLRenderer());

    std::vector<std::string> titleBases = { "asset/UI/", "asset/", "../../asset/UI/", "../../asset/" };
    bool firstTime = true;

    while (true) {
        // タイトル用ロゴ（初回またはスタートに戻ったあと）
        if (!titleTexture) {
            for (const std::string& base : titleBases) {
                titleTexture = renderer.loadTexture(base + "title.png");
                if (titleTexture) break;
            }
        }
        Uint64 titleStartTime = SDL_GetTicks();
        bool startGame = false;
        const float fallDuration = 1.0f;
        while (!gameOver && !startGame) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT) {
                    gameOver = true;
                    break;
                }
                if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                    if (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER) {
                        startGame = true;
                        break;
                    }
                    if (e.key.key == SDLK_ESCAPE) {
                        gameOver = true;
                        break;
                    }
                }
            }
            if (gameOver) break;
            if (startGame) break;
            float elapsed = (SDL_GetTicks() - titleStartTime) / 1000.0f;
            float fallProgress = (elapsed < fallDuration) ? (elapsed / fallDuration) : 1.0f;
            renderTitleScreen(fallProgress, elapsed);
            renderer.present();
            SDL_Delay(16);
        }
        if (gameOver) return;

        SDL_DestroyTexture(titleTexture);
        titleTexture = nullptr;

    if (!firstTime) {
        // スタートに戻った場合: トランジション・ロードをスキップしてメインループへ
    } else {
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    // 剣で切るようなスラッシュトランジション（Enter後、ロード画面へ移る前）
    {
        const float slashDuration = 0.38f;
        Uint64 slashStart = SDL_GetTicks();
        const float slashThick = 28.0f;
        while ((SDL_GetTicks() - slashStart) / 1000.0f < slashDuration) {
            float t = (SDL_GetTicks() - slashStart) / 1000.0f / slashDuration;
            if (t > 1.0f) t = 1.0f;
            float ease = t * t;
            float elapsedTitle = (slashStart - titleStartTime) / 1000.0f;
            renderTitleScreen(1.0f, elapsedTitle);
            float endX = (w + slashThick * 2) * ease;
            float endY = (h + slashThick * 2) * ease;
            int steps = 120;
            for (int i = 0; i <= steps; i++) {
                float s = static_cast<float>(i) / static_cast<float>(steps);
                int px = static_cast<int>(-slashThick + endX * s - slashThick / 2);
                int py = static_cast<int>(-slashThick + endY * s - slashThick / 2);
                renderer.drawUIFillRect(px, py, static_cast<int>(slashThick), static_cast<int>(slashThick), 255, 252, 220, 255);
            }
            renderer.present();
            SDL_Delay(16);
        }
    }
    
    // title.png を斜めに割った上三角形・下三角形で下に落とす
    if (titleTexture) {
        const float fallDuration = 0.55f;
        const int stripW = 16;
        Uint64 fallStart = SDL_GetTicks();
        while ((SDL_GetTicks() - fallStart) / 1000.0f < fallDuration) {
            float t = (SDL_GetTicks() - fallStart) / 1000.0f / fallDuration;
            if (t > 1.0f) t = 1.0f;
            float ease = t * t;
            int fallY = static_cast<int>(ease * (h + 80));
            renderer.clear();
            renderer.drawUIFillRect(0, 0, w, h, 15, 22, 60, 255);
            // 上三角形（落下位置に合わせてクリップ）
            for (int x = 0; x < w; x += stripW) {
                int x2 = (x + stripW < w) ? (x + stripW) : w;
                int yH = static_cast<int>(static_cast<float>(h) * x2 / w);
                if (yH > 0) {
                    renderer.setClipRect(x, fallY, x2 - x, yH);
                    renderer.drawUITexture(titleTexture, 0, fallY, w, h);
                }
            }
            renderer.clearClipRect();
            // 下三角形（落下位置に合わせてクリップ）
            for (int x = 0; x < w; x += stripW) {
                int x2 = (x + stripW < w) ? (x + stripW) : w;
                int y0 = static_cast<int>(static_cast<float>(h) * x / w);
                int yH = h - y0;
                if (yH > 0) {
                    renderer.setClipRect(x, fallY + y0, x2 - x, yH);
                    renderer.drawUITexture(titleTexture, 0, fallY, w, h);
                }
            }
            renderer.clearClipRect();
            renderer.present();
            SDL_Delay(16);
        }
        SDL_DestroyTexture(titleTexture);
        titleTexture = nullptr;
    }
    // マップのテクスチャを初期化
    map.initializeTextures(renderer);
    
    // Item_UI をプレイヤーと同じ asset 基準で再試行（表示されない場合の対策）
    {
        std::vector<std::string> itemPaths = {
            "asset/Item/Item_UI.png", "asset/item/Item_UI.png",
            "../../asset/Item/Item_UI.png", "../../asset/item/Item_UI.png"
        };
#ifdef _WIN32
        char exePath[MAX_PATH];
        if (GetModuleFileNameA(nullptr, exePath, MAX_PATH)) {
            std::string dir(exePath);
            size_t last = dir.find_last_of("\\/");
            if (last != std::string::npos) dir.resize(last + 1);
            itemPaths.push_back(dir + "asset\\Item\\Item_UI.png");
            itemPaths.push_back(dir + "asset\\item\\Item_UI.png");
            itemPaths.push_back(dir + "..\\..\\asset\\Item\\Item_UI.png");
            itemPaths.push_back(dir + "..\\..\\asset\\item\\Item_UI.png");
            itemPaths.push_back(dir + "..\\asset\\Item\\Item_UI.png");
            itemPaths.push_back(dir + "..\\asset\\item\\Item_UI.png");
        }
#endif
        map.tryLoadItemSpriteFromPaths(renderer, itemPaths);
    }
    
    // 描画用プレイヤー位置を論理位置に合わせる
    int ts = renderer.getTileSize();
    displayPlayerPixelX = static_cast<float>(map.getPlayerX() * ts);
    displayPlayerPixelY = static_cast<float>(map.getPlayerY() * ts);
    
    // プレイヤースプライトの読み込み（F=上, B=下, R=右, L=左）
    // 各画像は4フレームのアニメーション。複数パスを試す（作業ディレクトリがexeやプロジェクトで違うため）
    std::vector<std::string> assetBases;
    assetBases.push_back("asset/characters/player/");
    assetBases.push_back("../../asset/characters/player/");
#ifdef _WIN32
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH)) {
        std::string dir(exePath);
        size_t last = dir.find_last_of("\\/");
        if (last != std::string::npos) dir.resize(last + 1);
        assetBases.push_back(dir + "..\\..\\asset\\characters\\player\\");  // x64/Debug から
        assetBases.push_back(dir + "..\\asset\\characters\\player\\");       // Debug から
    }
#endif
    const int playerDisplaySize = 48;  // プレイヤー描画サイズ（タイル32より大きく表示）
    auto tryLoadPlayer = [&](Sprite& s, const char* name) {
        for (const auto& base : assetBases) {
            std::string path = base + name;
            if (s.load(renderer, path, 0, 0, 4, 0, 0, 0)) {
                s.setDrawSize(playerDisplaySize, playerDisplaySize);
                return;
            }
        }
    };
#ifdef _WIN32
    { char cwd[512]; if (GetCurrentDirectoryA(512, cwd)) std::cerr << "[起動] カレントディレクトリ: " << cwd << std::endl; }
#endif
    tryLoadPlayer(playerSpriteF, "player F.png");
    tryLoadPlayer(playerSpriteB, "player B.png");
    tryLoadPlayer(playerSpriteR, "player R.png");
    tryLoadPlayer(playerSpriteL, "player L.png");
    tryLoadPlayer(playerAttackSprite, "player_attack.png");
    tryLoadPlayer(playerDamageSprite, "player_damage_red.png");  // 4コマの赤い被ダメアニメ
    tryLoadPlayer(playerRecoverySprite, "player_recovery.png");
    if (!playerSpriteB.isLoaded()) {
        std::cerr << "[プレイヤー] アセットが見つかりません。上記カレントディレクトリから asset/characters/player/ に player F.png 等があるか確認してください。" << std::endl;
    }
    const int battlePlayerW = 128;
    const int battlePlayerH = 160;
    if (playerAttackSprite.isLoaded()) {
        playerAttackSprite.setDrawSize(battlePlayerW, battlePlayerH);
        playerAttackSprite.setLooping(false);
        playerAttackSprite.setAnimationSpeed(0.08f);
    }
    if (playerDamageSprite.isLoaded()) {
        playerDamageSprite.setDrawSize(battlePlayerW, battlePlayerH);
        playerDamageSprite.setLooping(false);
        playerDamageSprite.setAnimationSpeed(0.08f);
    }
    if (playerRecoverySprite.isLoaded()) {
        playerRecoverySprite.setDrawSize(battlePlayerW, battlePlayerH);
        playerRecoverySprite.setLooping(false);
        playerRecoverySprite.setAnimationSpeed(0.08f);
    }
    // バトルコマンド用アイコン（攻撃・魔法・道具・逃げる）
    std::vector<std::string> iconBases = { "asset/ui/", "asset/", "ui/", "../../asset/ui/", "../../asset/" };
    auto tryLoadIcon = [&](SDL_Texture*& tex, const char* name) {
        if (tex) return;
        for (const std::string& base : iconBases) {
            tex = renderer.loadTexture(base + name);
            if (tex) return;
        }
    };
    tryLoadIcon(battleIconAttack, "icon_sword.png");
    tryLoadIcon(battleIconMagic, "icon_magic.png");
    tryLoadIcon(battleIconItem, "icon_item.png");
    tryLoadIcon(battleIconRun, "icon_run.png");
    tryLoadIcon(gameoverTexture, "gameover.png");
    tryLoadIcon(gameclearTexture, "gameclear.png");
    std::vector<std::string> effectBases = { "asset/effect/", "asset/", "../../asset/effect/", "../../asset/" };
    // 斬撃エフェクト: 4x4 グリッド（16コマ）
    for (const std::string& base : effectBases) {
        if (slashEffectSprite.loadGrid(renderer, base + "slash_effect.png", 4, 4)) break;
    }
    if (slashEffectSprite.isLoaded()) {
        slashEffectSprite.setDrawSize(160, 160);
        slashEffectSprite.setLooping(false);
        slashEffectSprite.setAnimationSpeed(0.06f);
    }
    // ドラゴン炎エフェクト（effect/flame.png）3コマ（横1列）
    for (const std::string& base : effectBases) {
        if (flameEffectSprite.loadGrid(renderer, base + "flame.png", 3, 1)) break;
    }
    if (flameEffectSprite.isLoaded()) {
        flameEffectSprite.setDrawSize(200, 200);
        flameEffectSprite.setLooping(false);
        flameEffectSprite.setAnimationSpeed(0.12f);  // 3コマで約0.36秒
    }
    // 魔法エフェクト: 上から 5, 4, 4, 3 コマの行レイアウト（計16コマ）
    if (!magicEffectTexture) {
        for (const std::string& base : effectBases) {
            SDL_Texture* tex = renderer.loadTexture(base + "magic_effect.png");
            if (tex) {
                float tw, th;
                SDL_GetTextureSize(tex, &tw, &th);
                magicEffectTexture = tex;
                magicEffectCellW = static_cast<int>(tw) / 5;
                magicEffectCellH = static_cast<int>(th) / 4;
                break;
            }
        }
    }
    // アニメーション速度（約8フレーム/秒）
    playerSpriteF.setAnimationSpeed(0.125f);
    playerSpriteB.setAnimationSpeed(0.125f);
    playerSpriteR.setAnimationSpeed(0.125f);
    playerSpriteL.setAnimationSpeed(0.125f);
    
    // ロード画面：先に床を左から右へ敷き、そのあと勇者が進む
    {
        loadScreenRoadTexture = renderer.loadTexture("asset/tiles/bridge.png");
        if (!loadScreenRoadTexture) loadScreenRoadTexture = renderer.loadTexture("../../asset/tiles/bridge.png");
        const float loadTimeout = 30.0f;
        Uint64 loadStart = SDL_GetTicks();
        int w = renderer.getScreenWidth();
        int h = renderer.getScreenHeight();
        const int playerW = 48;
        const int roadH = 56;
        Uint64 loadLastTime = loadStart;

        // 第1段階：床を左から右へ敷く
        int roadExtent = 0;
        const int roadGrowPerFrame = 12;
        while (roadExtent < w && (SDL_GetTicks() - loadStart) / 1000.0f < loadTimeout) {
            Uint64 now = SDL_GetTicks();
            loadLastTime = now;
            roadExtent += roadGrowPerFrame;
            if (roadExtent > w) roadExtent = w;
            renderLoadScreen(roadExtent, -1);  // -1 = 勇者はまだ表示しない
            renderer.present();
            SDL_Delay(16);
        }

        // 第2段階：床の上を勇者が左から右へ歩く
        int loadWalkX = -40;
        const int rightEdge = w - playerW;
        while (loadWalkX < rightEdge && (SDL_GetTicks() - loadStart) / 1000.0f < loadTimeout) {
            Uint64 now = SDL_GetTicks();
            float deltaTime = (now - loadLastTime) / 1000.0f;
            loadLastTime = now;
            playerSpriteR.update(deltaTime);
            loadWalkX += 4;
            renderLoadScreen(w, loadWalkX);  // 床は全幅、勇者位置を更新
            renderer.present();
            SDL_Delay(16);
        }

        // 第3段階：ワープ演出（ぐるぐるを画面いっぱいに配置・目に優しい）
        const float warpDuration = 1.8f;
        Uint64 warpStart = SDL_GetTicks();
        const int numDots = 8;
        const float twoPi = 3.14159265f * 2.0f;
        const int cols = 5;
        const int rows = 4;
        const int cellW = w / cols;
        const int cellH = h / rows;
        const int radius = (cellW < cellH ? cellW : cellH) / 3;
        const int dotSize = (radius / 2 >= 4) ? (radius / 2) : 4;
        while ((SDL_GetTicks() - warpStart) / 1000.0f < warpDuration) {
            renderer.setCamera(0, 0);
            renderer.clear();
            renderer.drawUIFillRect(0, 0, w, h, 15, 22, 60, 255);
            int warpFrame = static_cast<int>((SDL_GetTicks() - warpStart) * 60 / 1000);
            for (int row = 0; row < rows; row++) {
                for (int col = 0; col < cols; col++) {
                    int cx = cellW * col + cellW / 2;
                    int cy = cellH * row + cellH / 2;
                    int highlight = (warpFrame / 3 + row + col) % numDots;
                    for (int i = 0; i < numDots; i++) {
                        float angleRad = static_cast<float>(i) * (twoPi / static_cast<float>(numDots));
                        int dx = static_cast<int>(radius * std::cos(angleRad));
                        int dy = static_cast<int>(radius * std::sin(angleRad));
                        int px = cx + dx - dotSize / 2;
                        int py = cy + dy - dotSize / 2;
                        bool bright = (i == highlight);
                        if (bright)
                            renderer.drawUIFillRect(px, py, dotSize, dotSize, 255, 255, 220, 255);
                        else
                            renderer.drawUIFillRect(px, py, dotSize, dotSize, 80, 90, 140, 255);
                    }
                }
            }
            renderer.present();
            SDL_Delay(16);
        }

        // フェードアウト（ワープ画面 → だんだん黒）
        const float fadeOutDuration = 0.8f;
        Uint64 fadeOutStart = SDL_GetTicks();
        while ((SDL_GetTicks() - fadeOutStart) / 1000.0f < fadeOutDuration) {
            float t = (SDL_GetTicks() - fadeOutStart) / 1000.0f / fadeOutDuration;
            if (t > 1.0f) t = 1.0f;
            float ease = t * t;  // イージング：ゆっくり始めてだんだん暗く
            int overlayAlpha = static_cast<int>(ease * 255);
            if (overlayAlpha > 255) overlayAlpha = 255;
            renderer.setCamera(0, 0);
            renderer.clear();
            renderer.drawUIFillRect(0, 0, w, h, 15, 22, 60, 255);
            int warpFrame = static_cast<int>((SDL_GetTicks() - warpStart) * 60 / 1000);
            for (int row = 0; row < rows; row++) {
                for (int col = 0; col < cols; col++) {
                    int cx = cellW * col + cellW / 2;
                    int cy = cellH * row + cellH / 2;
                    int highlight = (warpFrame / 3 + row + col) % numDots;
                    for (int i = 0; i < numDots; i++) {
                        float angleRad = static_cast<float>(i) * (twoPi / static_cast<float>(numDots));
                        int dx = static_cast<int>(radius * std::cos(angleRad));
                        int dy = static_cast<int>(radius * std::sin(angleRad));
                        int px = cx + dx - dotSize / 2;
                        int py = cy + dy - dotSize / 2;
                        bool bright = (i == highlight);
                        if (bright)
                            renderer.drawUIFillRect(px, py, dotSize, dotSize, 255, 255, 220, 255);
                        else
                            renderer.drawUIFillRect(px, py, dotSize, dotSize, 80, 90, 140, 255);
                    }
                }
            }
            renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, overlayAlpha);
            renderer.present();
            SDL_Delay(16);
        }

        // フェードイン（黒 → だんだんマップが見える）
        const float fadeInDuration = 0.8f;
        Uint64 fadeInStart = SDL_GetTicks();
        while ((SDL_GetTicks() - fadeInStart) / 1000.0f < fadeInDuration) {
            float t = (SDL_GetTicks() - fadeInStart) / 1000.0f / fadeInDuration;
            if (t > 1.0f) t = 1.0f;
            float ease = 1.0f - (1.0f - t) * (1.0f - t);  // イージング：ゆっくり明るくなって最後にはっきり
            int overlayAlpha = 255 - static_cast<int>(ease * 255);
            if (overlayAlpha < 0) overlayAlpha = 0;
            renderGame(0.016f);
            renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, overlayAlpha);
            renderer.present();
            SDL_Delay(16);
        }

        if (loadScreenRoadTexture) { SDL_DestroyTexture(loadScreenRoadTexture); loadScreenRoadTexture = nullptr; }
    }
    
    // プレイヤー名の入力（簡易版）
    std::string playerName = "勇者";
    player.setName(playerName);
    firstTime = false;
    }  // end 初回のみ

    // メインループ
    Uint64 lastTime = SDL_GetTicks();
    const float targetFPS = 60.0f;
    const float frameTime = 1000.0f / targetFPS;
    
    while (!gameOver) {
        Uint64 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        
        // イベント処理
        Direction dir = processSDLEvents();
        
        switch (dir) {
            case Direction::UP:
            case Direction::DOWN:
            case Direction::LEFT:
            case Direction::RIGHT:
                processMovement(dir);
                break;
                
            case Direction::STATUS:
                showStatusScreen();
                break;
                
            case Direction::QUIT:
                gameOver = true;
                break;
                
            default:
                break;
        }
        
        // プレイヤーアニメーション更新（4フレーム用）
        playerSpriteF.update(deltaTime);
        playerSpriteB.update(deltaTime);
        playerSpriteR.update(deltaTime);
        playerSpriteL.update(deltaTime);
        
        // 描画位置を論理位置に補間（1マス約0.2秒で着く、一般的なRPGの歩行速度）
        {
            int ts = renderer.getTileSize();
            float targetX = static_cast<float>(map.getPlayerX() * ts);
            float targetY = static_cast<float>(map.getPlayerY() * ts);
            const float moveLerp = 0.14f;
            displayPlayerPixelX += (targetX - displayPlayerPixelX) * moveLerp;
            displayPlayerPixelY += (targetY - displayPlayerPixelY) * moveLerp;
        }
        
        // レンダリング
        renderGame(deltaTime);
        
        // FPS制御
        Uint64 frameEndTime = SDL_GetTicks();
        float elapsed = frameEndTime - currentTime;
        if (elapsed < frameTime) {
            SDL_Delay(static_cast<Uint32>(frameTime - elapsed));
        }
        
        // プレイヤーが死んでいる場合
        if (!player.isAlive() && !gameOver) {
            gameOver = true;
        }
    }
    if (!player.isAlive()) {
        bool restart = showGameOverScreen();
        if (!restart) return;
        resetForNewGame();
        for (const std::string& base : titleBases) {
            titleTexture = renderer.loadTexture(base + "title.png");
            if (titleTexture) break;
        }
        continue;
    }
    if (dragonsDefeated >= 2) {
        // バトル内でクリア画面を出していない場合だけ表示（出済みならスキップ）
        if (!gameClearShownInBattle) {
            bool restart = showGameClearScreen();
            if (!restart) return;
        }
        // ゲームオーバーと同様：リセットしてタイトルへ
        resetForNewGame();
        for (const std::string& base : titleBases) {
            titleTexture = renderer.loadTexture(base + "title.png");
            if (titleTexture) break;
        }
        continue;
    }
    break;
    }  // end while (true)
}

void Game::runConsole() {
    std::cout << "╔════════════════════════════════════╗" << std::endl;
    std::cout << "║   Sword of Oath                    ║" << std::endl;
    std::cout << "╚════════════════════════════════════╝" << std::endl;
    std::cout << "\nようこそ、冒険者よ！" << std::endl;
    std::cout << "ダンジョンを探索して敵を倒そう！" << std::endl;
    std::cout << "\nあなたの名前を入力してください: ";
    std::string playerName;
    std::getline(std::cin, playerName);
    if (playerName.empty()) {
        playerName = "勇者";
    }
    player.setName(playerName);
    std::cout << "\n" << player.getFullName() << "として冒険が始まる！" << std::endl;
    Input::waitForAnyKey();
    
    while (!gameOver) {
        map.display();
        displayGameInfo();
        
        Direction dir = Input::getInput();
        
        switch (dir) {
            case Direction::UP:
            case Direction::DOWN:
            case Direction::LEFT:
            case Direction::RIGHT:
                processMovement(dir);
                break;
                
            case Direction::STATUS:
                map.clearScreen();
                player.displayStatus();
                Input::waitForAnyKey();
                break;
                
            case Direction::QUIT:
                std::cout << "\nゲームを終了します。お疲れ様でした！" << std::endl;
                gameOver = true;
                break;
                
            default:
                break;
        }
        
        if (!player.isAlive() && !gameOver) {
            map.clearScreen();
            std::cout << "\n*** ゲームオーバー ***" << std::endl;
            std::cout << "最終エリア: " << currentArea << std::endl;
            std::cout << "勝利したバトル数: " << battlesWon << std::endl;
            gameOver = true;
        }
    }
}

Direction Game::processSDLEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            return Direction::QUIT;
        }
        
        if (event.type == SDL_EVENT_KEY_DOWN) {
            if (event.key.repeat) continue;  // 長押しのリピートは無視＝タップ押しのような1回だけ移動
            SDL_Keycode key = event.key.key;
            
            if (key == 'w' || key == 'W' || key == SDLK_UP) {
                return Direction::UP;
            } else if (key == 's' || key == 'S' || key == SDLK_DOWN) {
                return Direction::DOWN;
            } else if (key == 'a' || key == 'A' || key == SDLK_LEFT) {
                return Direction::LEFT;
            } else if (key == 'd' || key == 'D' || key == SDLK_RIGHT) {
                return Direction::RIGHT;
            } else if (key == 'q' || key == 'Q' || key == SDLK_ESCAPE) {
                return Direction::QUIT;
            } else if (key == 'i' || key == 'I') {
                return Direction::STATUS;
            }
        }
    }
    
    return Direction::NONE;
}

// 簡易 5x7 ビットマップフォント（Sword of Oath 用）。各文字は7行×5ビット
namespace {
    const unsigned char FONT_W = 5, FONT_H = 7;
    const unsigned char font_S[7]  = { 14, 16, 16, 14,  1,  1, 14 };
    const unsigned char font_O[7]  = { 14, 17, 17, 17, 17, 17, 14 };
    const unsigned char font_o[7]  = {  0, 14, 17, 17, 17, 14,  0 };
    const unsigned char font_w[7]  = {  0, 17, 17, 17, 21, 10,  0 };
    const unsigned char font_r[7]  = {  0,  0, 22, 25, 24, 16,  0 };
    const unsigned char font_d[7]  = {  2,  2, 14, 18, 18, 14,  0 };
    const unsigned char font_a[7]  = {  0,  0, 14,  1, 15, 17, 15 };
    const unsigned char font_t[7]  = {  4,  4, 31,  4,  4,  4,  0 };
    const unsigned char font_h[7]  = { 16, 16, 30, 17, 17, 17,  0 };
    const unsigned char font_f[7]  = { 14, 16, 31, 16, 16, 16,  0 };
    const unsigned char font_sp[7] = {  0,  0,  0,  0,  0,  0,  0 };
    const unsigned char font_E[7]  = { 31, 16, 16, 30, 16, 16, 31 };
    const unsigned char font_n[7]  = {  0,  0, 22, 25, 25, 25,  0 };
    const unsigned char font_e[7]  = {  0,  0, 14, 17, 31, 16, 14 };
    const unsigned char font_1[7]  = {  4, 12,  4,  4,  4,  4, 14 };
    const unsigned char font_2[7]  = { 14, 17,  1, 14, 16, 16, 31 };
    const unsigned char font_3[7]  = { 14, 17,  1,  6,  1, 17, 14 };
    const unsigned char font_4[7]  = {  2,  6, 10, 18, 31,  2,  2 };
    const unsigned char font_l[7]  = { 16, 16, 16, 16, 16, 16, 14 };
    const unsigned char font_i[7]  = {  4,  0,  4,  4,  4,  4, 14 };
    const unsigned char font_m[7]  = {  0,  0, 21, 27, 21, 17, 17 };
    const unsigned char font_c[7]  = {  0,  0, 14, 16, 16, 16, 14 };
    const unsigned char font_k[7]  = { 16, 18, 20, 24, 20, 18, 17 };
    const unsigned char font_G[7]  = { 14, 16, 16, 19, 17, 17, 14 };
    const unsigned char font_b[7]  = { 16, 16, 30, 17, 17, 17, 30 };
    const unsigned char font_W[7]  = { 17, 17, 17, 21, 21, 27, 17 };
    const unsigned char font_D[7]  = { 30, 17, 17, 17, 17, 17, 30 };
    const unsigned char font_g[7]  = {  0,  0, 15, 17, 15,  1, 14 };
    const unsigned char font_K[7]  = { 17, 18, 20, 24, 20, 18, 17 };
    const unsigned char font_L[7]  = { 16, 16, 16, 16, 16, 16, 31 };
    const unsigned char font_u[7]  = {  0,  0, 17, 17, 17, 19, 14 };
    const unsigned char font_0[7]  = { 14, 17, 19, 21, 25, 17, 14 };
    const unsigned char font_5[7]  = { 31, 16, 30,  1,  1, 17, 14 };
    const unsigned char font_6[7]  = { 14, 16, 16, 30, 17, 17, 14 };
    const unsigned char font_7[7]  = { 31,  1,  2,  4,  4,  4,  4 };
    const unsigned char font_8[7]  = { 14, 17, 17, 14, 17, 17, 14 };
    const unsigned char font_9[7]  = { 14, 17, 17, 15,  1,  1, 14 };
    const unsigned char font_gt[7] = {  8,  4,  2,  1,  2,  4,  8 };  // >
    const unsigned char font_ex[7] = {  4,  4,  4,  4,  0,  4,  4 };  // !
    const unsigned char font_col[7]= {  0,  4,  4,  0,  4,  4,  0 };   // :

    const unsigned char* getCharBitmap(char c) {
        switch (c) {
            case 'S': return font_S; case 's': return font_S;
            case 'O': return font_O; case 'o': return font_o;
            case 'w': return font_w; case 'W': return font_W;
            case 'r': return font_r; case 'R': return font_r;
            case 'd': return font_d; case 'D': return font_D;
            case 'a': return font_a; case 'A': return font_a;
            case 't': return font_t; case 'T': return font_t;
            case 'h': return font_h; case 'H': return font_h;
            case 'f': return font_f; case 'F': return font_f;
            case 'E': return font_E; case 'e': return font_e;
            case 'n': return font_n; case 'N': return font_n;
            case 'l': return font_l; case 'L': return font_L;
            case 'i': return font_i; case 'I': return font_i;
            case 'm': return font_m; case 'M': return font_m;
            case 'c': return font_c; case 'C': return font_c;
            case 'k': return font_k; case 'K': return font_K;
            case 'G': return font_G; case 'g': return font_g;
            case 'b': return font_b; case 'B': return font_b;
            case 'u': return font_u; case 'U': return font_u;
            case '1': return font_1; case '2': return font_2;
            case '3': return font_3; case '4': return font_4;
            case '0': return font_0; case '5': return font_5;
            case '6': return font_6; case '7': return font_7;
            case '8': return font_8; case '9': return font_9;
            case '>': return font_gt; case '!': return font_ex;
            case ':': return font_col;
            default:  return font_sp;
        }
    }

    void drawTitleString(Renderer& r, int x, int y, int scale, const char* str, int r_, int g_, int b_) {
        for (int i = 0; str[i]; i++) {
            const unsigned char* bmp = getCharBitmap(str[i]);
            int cx = x + i * (FONT_W + 1) * scale;
            for (int row = 0; row < FONT_H; row++) {
                for (int col = 0; col < FONT_W; col++) {
                    if (bmp[row] & (1 << (FONT_W - 1 - col))) {
                        r.drawUIFillRect(cx + col * scale, y + row * scale, scale, scale, r_, g_, b_, 255);
                    }
                }
            }
        }
    }

    // UTF-8 の1文字を取得し、p を次に進める。非ASCIIはプレースホルダ用に 0 を返す（描画側で四角を描く）
    int nextUtf8OrAscii(const char*& p) {
        unsigned char c = static_cast<unsigned char>(*p);
        if (c == 0) return -1;
        if (c < 0x80) { p++; return c; }
        if (c >= 0xC2 && c <= 0xDF) { p += 2; return 0; }
        if (c >= 0xE0 && c <= 0xEF) { p += 3; return 0; }
        if (c >= 0xF0 && c <= 0xF4) { p += 4; return 0; }
        p++; return 0;
    }

    void drawLogLine(Renderer& r, int x, int y, int scale, const std::string& line, int r_, int g_, int b_, int maxWidth) {
        const int charW = (FONT_W + 1) * scale;
        const int placeholderW = charW;
        int cx = x;
        const char* p = line.c_str();
        while (*p) {
            if (maxWidth > 0 && cx - x >= maxWidth) break;
            int c = nextUtf8OrAscii(p);
            if (c < 0) break;
            int advance = (c >= 32 && c < 127) ? charW : placeholderW;
            if (maxWidth > 0 && cx - x + advance > maxWidth) break;
            if (c >= 32 && c < 127) {
                const unsigned char* bmp = getCharBitmap(static_cast<char>(c));
                for (int row = 0; row < FONT_H; row++) {
                    for (int col = 0; col < FONT_W; col++) {
                        if (bmp[row] & (1 << (FONT_W - 1 - col))) {
                            r.drawUIFillRect(cx + col * scale, y + row * scale, scale, scale, r_, g_, b_, 255);
                        }
                    }
                }
            }
            cx += advance;
        }
    }

    void hsvToRgb(float h, float s, float v, int& r, int& g, int& b) {
        float c = v * s;
        float x = c * (1.0f - std::abs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
        float m = v - c;
        float rr = 0, gg = 0, bb = 0;
        if (h < 60) { rr = c; gg = x; bb = 0; }
        else if (h < 120) { rr = x; gg = c; bb = 0; }
        else if (h < 180) { rr = 0; gg = c; bb = x; }
        else if (h < 240) { rr = 0; gg = x; bb = c; }
        else if (h < 300) { rr = x; gg = 0; bb = c; }
        else { rr = c; gg = 0; bb = x; }
        r = static_cast<int>((rr + m) * 255);
        g = static_cast<int>((gg + m) * 255);
        b = static_cast<int>((bb + m) * 255);
    }

    void drawTitleStringRainbow(Renderer& r, int x, int y, int scale, const char* str, float timeSec) {
        for (int i = 0; str[i]; i++) {
            float hue = std::fmod(timeSec * 90.0f + i * 45.0f, 360.0f);
            if (hue < 0) hue += 360.0f;
            int rr, gg, bb;
            hsvToRgb(hue, 1.0f, 1.0f, rr, gg, bb);
            const unsigned char* bmp = getCharBitmap(str[i]);
            int cx = x + i * (FONT_W + 1) * scale;
            for (int row = 0; row < FONT_H; row++) {
                for (int col = 0; col < FONT_W; col++) {
                    if (bmp[row] & (1 << (FONT_W - 1 - col))) {
                        r.drawUIFillRect(cx + col * scale, y + row * scale, scale, scale, rr, gg, bb, 255);
                    }
                }
            }
        }
    }
}

void Game::renderTitleScreen(float fallProgress, float timeSec) {
    renderer.clear();
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    renderer.drawUIFillRect(0, 0, w, h, 20, 30, 80, 255);
    
    int panelW = 520;
    int panelH = 280;
    int panelX = (w - panelW) / 2;
    int panelY = (h - panelH) / 2 - 40;
    renderer.drawUIFillRect(panelX, panelY, panelW, panelH, 40, 50, 100, 230);
    renderer.drawUIRect(panelX, panelY, panelW, panelH, 180, 150, 80, 255);
    renderer.drawUIRect(panelX + 3, panelY + 3, panelW - 6, panelH - 6, 120, 100, 50, 255);
    
    const char* titleStr = "Sword of Oath";
    const int scale = 3;
    int titleW = static_cast<int>(std::strlen(titleStr)) * (FONT_W + 1) * scale;
    int titleH = FONT_H * scale;
    int titleX = (w - titleW) / 2;
    int titleYEnd = panelY + (panelH - titleH) / 2 - 15;
    int titleYStart = panelY - titleH - 80;
    float easeOut = 1.0f - (1.0f - fallProgress) * (1.0f - fallProgress);
    int titleY = titleYStart + static_cast<int>((titleYEnd - titleYStart) * easeOut);
    drawTitleStringRainbow(renderer, titleX, titleY, scale, titleStr, timeSec);
    
    // title.png はタイトル画面では表示しない（Enter後の斜め割り落下用にのみ使用）
    
    // 「Enterでスタート」＝ "Enter to Start" のヒント帯
    int hintH = 36;
    int hintY = h - hintH - 40;
    renderer.drawUIFillRect(w/2 - 180, hintY, 360, hintH, 0, 0, 0, 180);
    renderer.drawUIRect(w/2 - 180, hintY, 360, hintH, 200, 180, 100, 255);
    const char* enterStr = "Enter to Start";
    const int hintScale = 2;
    int enterW = static_cast<int>(std::strlen(enterStr)) * (FONT_W + 1) * hintScale;
    int enterX = (w - enterW) / 2;
    int enterY = hintY + (hintH - FONT_H * hintScale) / 2;
    drawTitleString(renderer, enterX, enterY, hintScale, enterStr, 255, 230, 180);
}

void Game::renderLoadScreen(int roadWidth, int heroX) {
    renderer.setCamera(0, 0);
    renderer.clear();
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    renderer.drawUIFillRect(0, 0, w, h, 15, 22, 60, 255);
    const int playerW = 48;
    const int playerH = 48;
    int playerY = h - playerH - 24;
    const int roadH = 56;
    int roadY = h - roadH;
    // 床：roadWidth の幅で左から描画（第1段階で伸び、第2段階では全幅）
    if (loadScreenRoadTexture && roadWidth > 0) {
        int drawW = roadWidth;
        if (drawW > w) drawW = w;
        renderer.drawUITexture(loadScreenRoadTexture, 0, roadY, drawW, roadH);
    }
    // 勇者：heroX >= 0 のときだけ表示（第2段階）
    if (heroX >= 0) {
        if (playerSpriteR.isLoaded()) {
            playerSpriteR.draw(renderer, heroX, playerY, -1);
        } else if (playerSpriteB.isLoaded()) {
            playerSpriteB.draw(renderer, heroX, playerY, -1);
        }
    }
}

void Game::renderBattleScreen(const Battle& battle, bool drawPlayer, int enemyAlpha) {
    renderer.setCamera(0, 0);
    renderer.clear();
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    renderer.drawUIFillRect(0, 0, w, h, 25, 15, 45, 255);
    const Enemy& e = battle.getEnemy();
    int pad = 24;
    int barH = 22;

    const int battlePlayerW = 128;
    const int battlePlayerH = 160;
    const int playerX = pad + 40;
    const int playerY = h / 2 - battlePlayerH / 2;
    // 戦闘時は敵方向（右向き）で、player R.png の4コマ目を待機ポーズとして表示
    const int battleIdleFrame = 3;  // 4コマ目（0始まり）
    if (drawPlayer) {
        if (playerSpriteR.isLoaded()) {
            playerSpriteR.setDrawSize(battlePlayerW, battlePlayerH);
            playerSpriteR.draw(renderer, playerX, playerY, battleIdleFrame);
            playerSpriteR.setDrawSize(48, 48);
        } else if (playerSpriteB.isLoaded()) {
            playerSpriteB.setDrawSize(battlePlayerW, battlePlayerH);
            playerSpriteB.draw(renderer, playerX, playerY, battleIdleFrame);
            playerSpriteB.setDrawSize(48, 48);
        } else {
            renderer.drawUIFillRect(playerX + 8, playerY + 8, battlePlayerW - 16, battlePlayerH - 16, 255, 220, 100, 255);
        }
    }

    const int enemySpriteSize = (e.getDisplayName() == "Dragon") ? 200 : 128;  // ドラゴンは大きく表示
    const int enemyAreaX = w - 320;
    const int enemyNameY = 48;
    const int enemyBarW = 260;
    renderer.drawUIFillRect(enemyAreaX - 8, enemyNameY - 28, enemyBarW + 24, 54, 18, 15, 42, 240);
    renderer.drawUIRect(enemyAreaX - 8, enemyNameY - 28, enemyBarW + 24, 54, 100, 85, 50, 255);
    std::string enemyNameWithLevel = e.getName() + " Lv." + std::to_string(e.getLevel());
    if (TextRenderer::isReady()) {
        SDL_Texture* nameTex = TextRenderer::createTexture(enemyNameWithLevel, 20, 120, 255, 255);
        if (nameTex) {
            float tw = 0, th = 0;
            SDL_GetTextureSize(nameTex, &tw, &th);
            renderer.drawUITexture(nameTex, enemyAreaX, enemyNameY - 24, static_cast<int>(tw), static_cast<int>(th));
            SDL_DestroyTexture(nameTex);
        }
    } else {
        drawTitleString(renderer, enemyAreaX, enemyNameY - 24, 2, e.getDisplayName().c_str(), 255, 220, 180);
    }
    renderer.drawUIFillRect(enemyAreaX, enemyNameY + 2, enemyBarW, barH, 50, 0, 0, 255);
    int eW = (e.getMaxHp() > 0) ? (enemyBarW * e.getHp() / e.getMaxHp()) : 0;
    if (eW > 0) renderer.drawUIFillRect(enemyAreaX, enemyNameY + 2, eW, barH, 220, 50, 50, 255);
    renderer.drawUIRect(enemyAreaX, enemyNameY + 2, enemyBarW, barH, 255, 255, 255, 255);

    int ex = w - enemySpriteSize - 60;
    int ey = h / 2 - enemySpriteSize / 2;
    // 敵被ダメ時：XXX_damage.png があれば点滅で表示。enemyAlpha でフェードアウト（勝利後）
    bool enemyFlashBlink = (enemyDamageFlashUntil != 0 && SDL_GetTicks() < enemyDamageFlashUntil && ((SDL_GetTicks() / 60) % 2) == 0);
    if (currentEnemyTexture && enemyAlpha > 0) {
        SDL_Texture* drawTex = (enemyFlashBlink && currentEnemyDamageTexture) ? currentEnemyDamageTexture : currentEnemyTexture;
        if (enemyAlpha < 255) {
            SDL_SetTextureAlphaMod(drawTex, static_cast<Uint8>(enemyAlpha));
        }
        renderer.drawUITexture(drawTex, ex, ey, enemySpriteSize, enemySpriteSize);
        if (enemyAlpha < 255) {
            SDL_SetTextureAlphaMod(drawTex, 255);
        }
    }

    // 戦闘ログを敵の足元付近に配置（やや大きめ表示）
    const int logBoxW = 340;
    const int logScale = 2;
    const int logLineHeight = FONT_H * logScale + 6;
    const int maxLogLines = 6;
    const int logPad = 14;
    const int logBoxH = maxLogLines * logLineHeight + logPad * 2;
    int logX = ex + (enemySpriteSize - logBoxW) / 2;
    if (logX < pad) logX = pad;
    int logY = ey + enemySpriteSize + 8;
    int logContentX = logX + logPad;
    int logContentY = logY + logPad;
    int logContentW = logBoxW - logPad * 2;
    renderer.drawUIFillRect(logX, logY, logBoxW, logBoxH, 18, 15, 42, 240);
    renderer.drawUIRect(logX, logY, logBoxW, logBoxH, 100, 85, 50, 255);
    int startIdx = battleLog.size() > static_cast<size_t>(maxLogLines)
        ? static_cast<int>(battleLog.size()) - maxLogLines : 0;
    const int logFontHeight = 20;
    if (TextRenderer::isReady()) {
        for (int i = 0; i < maxLogLines && (startIdx + i) < static_cast<int>(battleLog.size()); i++) {
            std::string line = battleLog[startIdx + i];
            int r = 220, g = 255, b = 255;
            if (!line.empty() && static_cast<unsigned char>(line[0]) == 0x01) {
                line = line.substr(1);
                r = 255; g = 80; b = 80;
            }
            SDL_Texture* lineTex = TextRenderer::createTexture(line, logFontHeight, r, g, b);
            if (lineTex) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(lineTex, &tw, &th);
                int drawW = static_cast<int>(tw);
                if (drawW > logContentW) drawW = logContentW;
                renderer.drawUITexture(lineTex, logContentX, logContentY + i * logLineHeight, drawW, static_cast<int>(th));
                SDL_DestroyTexture(lineTex);
            }
        }
    } else {
        for (int i = 0; i < maxLogLines && (startIdx + i) < static_cast<int>(battleLog.size()); i++) {
            std::string line = battleLog[startIdx + i];
            int r = 255, g = 240, b = 220;
            if (!line.empty() && static_cast<unsigned char>(line[0]) == 0x01) {
                line = line.substr(1);
                r = 255; g = 80; b = 80;
            }
            drawLogLine(renderer, logContentX, logContentY + i * logLineHeight, logScale,
                line, r, g, b, logContentW);
        }
    }

    int barW = 280;
    int py = h - 160;
    // 勇者名・レベル表示（四角の内側に収めて表示）
    const int playerNameBoxH = 50;
    const int playerNameY = py - 26;
    const int nameBoxW = barW + 24;
    renderer.drawUIFillRect(pad, playerNameY - 24, nameBoxW, playerNameBoxH, 18, 15, 42, 240);
    renderer.drawUIRect(pad, playerNameY - 24, nameBoxW, playerNameBoxH, 100, 85, 50, 255);
    std::string playerNameWithLevel = player.getFullName() + " Lv." + std::to_string(player.getLevel());
    // レベルに応じたきらきら（Lv10で最大、それ以降は同じ光り方）
    float levelFactor = std::min(1.0f, player.getLevel() / 10.0f);
    float phase = (std::sin(SDL_GetTicks() / 400.0) + 1.0f) * 0.5f;
    int nameR = std::min(255, 255 + static_cast<int>(20 * levelFactor * phase));
    int nameG = std::min(255, 230 + static_cast<int>(25 * levelFactor * phase));
    int nameB = std::min(255, 180 + static_cast<int>(55 * levelFactor * phase));
    if (TextRenderer::isReady()) {
        SDL_Texture* nameTex = TextRenderer::createTexture(playerNameWithLevel, 20, nameR, nameG, nameB);
        if (nameTex) {
            float tw = 0, th = 0;
            SDL_GetTextureSize(nameTex, &tw, &th);
            int tx = pad + (nameBoxW - static_cast<int>(tw)) / 2;
            if (tx < pad + 8) tx = pad + 8;
            int ty = playerNameY - 24 + (playerNameBoxH - static_cast<int>(th)) / 2;
            renderer.drawUITexture(nameTex, tx, ty, static_cast<int>(tw), static_cast<int>(th));
            SDL_DestroyTexture(nameTex);
        }
    } else {
        int ty = playerNameY - 24 + (playerNameBoxH - FONT_H * 2) / 2;
        drawTitleString(renderer, pad + 8, ty, 2, playerNameWithLevel.c_str(), nameR, nameG, nameB);
    }
    renderer.drawUIFillRect(pad, py, barW, barH, 50, 0, 0, 255);
    int pHpW = (player.getMaxHp() > 0) ? (barW * player.getHp() / player.getMaxHp()) : 0;
    if (pHpW > 0) renderer.drawUIFillRect(pad, py, pHpW, barH, 255, 0, 0, 255);
    renderer.drawUIRect(pad, py, barW, barH, 255, 255, 255, 255);
    std::string hpStr = "HP " + std::to_string(player.getHp()) + "/" + std::to_string(player.getMaxHp());
    if (TextRenderer::isReady()) {
        SDL_Texture* hpTex = TextRenderer::createTexture(hpStr, 18, 255, 255, 255);
        if (hpTex) {
            float tw = 0, th = 0;
            SDL_GetTextureSize(hpTex, &tw, &th);
            renderer.drawUITexture(hpTex, pad + barW + 10, py + (barH - static_cast<int>(th)) / 2, static_cast<int>(tw), static_cast<int>(th));
            SDL_DestroyTexture(hpTex);
        }
    }
    renderer.drawUIFillRect(pad, py + 32, barW, barH, 0, 0, 50, 255);
    int pMpW = (player.getMaxMp() > 0) ? (barW * player.getMp() / player.getMaxMp()) : 0;
    if (pMpW > 0) renderer.drawUIFillRect(pad, py + 32, pMpW, barH, 0, 150, 255, 255);
    renderer.drawUIRect(pad, py + 32, barW, barH, 255, 255, 255, 255);
    std::string mpStr = "MP " + std::to_string(player.getMp()) + "/" + std::to_string(player.getMaxMp());
    if (TextRenderer::isReady()) {
        SDL_Texture* mpTex = TextRenderer::createTexture(mpStr, 18, 255, 255, 255);
        if (mpTex) {
            float tw = 0, th = 0;
            SDL_GetTextureSize(mpTex, &tw, &th);
            renderer.drawUITexture(mpTex, pad + barW + 10, py + 32 + (barH - static_cast<int>(th)) / 2, static_cast<int>(tw), static_cast<int>(th));
            SDL_DestroyTexture(mpTex);
        }
    }

    int menuY = h - 72;
    int menuBoxW = 140;
    int menuBoxH = 44;
    int gap = 16;
    int menuTotalW = 4 * menuBoxW + 3 * gap;
    int menuStartX = (w - menuTotalW) / 2;
    const int iconSize = 32;
    const int labelScale = 2;
    const char* labels[] = { "Attack", "Magic", "Item", "Run" };
    SDL_Texture* icons[] = { battleIconAttack, battleIconMagic, battleIconItem, battleIconRun };
    for (int i = 0; i < 4; i++) {
        int mx = menuStartX + i * (menuBoxW + gap);
        renderer.drawUIFillRect(mx, menuY, menuBoxW, menuBoxH, 40, 35, 70, 255);
        renderer.drawUIRect(mx, menuY, menuBoxW, menuBoxH, 180, 150, 80, 255);
        int ix = mx + 6;
        int iy = menuY + (menuBoxH - iconSize) / 2;
        if (icons[i]) {
            renderer.drawUITexture(icons[i], ix, iy, iconSize, iconSize);
        }
        int textX = ix + iconSize + 6;
        int textY = menuY + (menuBoxH - FONT_H * labelScale) / 2;
        drawTitleString(renderer, textX, textY, labelScale, labels[i], 255, 240, 220);
        char num[2] = { static_cast<char>('1' + i), '\0' };
        drawTitleString(renderer, mx + menuBoxW - 18, menuY + 4, 2, num, 200, 200, 200);
    }
}

void Game::playAttackAnimation(const Battle& battle) {
    if (!playerAttackSprite.isLoaded()) return;
    int h = renderer.getScreenHeight();
    const int pad = 24;
    const int battlePlayerW = 128;
    const int battlePlayerH = 160;
    int playerX = pad + 40;
    int playerY = h / 2 - battlePlayerH / 2;
    playerAttackSprite.resetAnimation();
    const float duration = 0.45f;
    Uint64 start = SDL_GetTicks();
    Uint64 last = start;
    while ((SDL_GetTicks() - start) / 1000.0f < duration) {
        Uint64 now = SDL_GetTicks();
        float deltaTime = (now - last) / 1000.0f;
        last = now;
        renderBattleScreen(battle, false);
        playerAttackSprite.update(deltaTime);
        playerAttackSprite.draw(renderer, playerX, playerY, -1);
        renderer.present();
        SDL_Delay(16);
    }
}

void Game::playDamageAnimation(const Battle& battle) {
    if (!playerDamageSprite.isLoaded()) return;
    int h = renderer.getScreenHeight();
    const int pad = 24;
    const int battlePlayerW = 128;
    const int battlePlayerH = 160;
    int playerX = pad + 40;
    int playerY = h / 2 - battlePlayerH / 2;
    playerDamageSprite.resetAnimation();
    const float duration = 0.45f;
    Uint64 start = SDL_GetTicks();
    Uint64 last = start;
    while ((SDL_GetTicks() - start) / 1000.0f < duration) {
        Uint64 now = SDL_GetTicks();
        float deltaTime = (now - last) / 1000.0f;
        last = now;
        renderBattleScreen(battle, false);
        playerDamageSprite.update(deltaTime);
        playerDamageSprite.draw(renderer, playerX, playerY, -1);
        renderer.present();
        SDL_Delay(16);
    }
}

void Game::playRecoveryAnimation(const Battle& battle) {
    if (!playerRecoverySprite.isLoaded()) return;
    int h = renderer.getScreenHeight();
    const int pad = 24;
    const int battlePlayerW = 128;
    const int battlePlayerH = 160;
    int playerX = pad + 40;
    int playerY = h / 2 - battlePlayerH / 2;
    playerRecoverySprite.resetAnimation();
    const float duration = 0.45f;
    Uint64 start = SDL_GetTicks();
    Uint64 last = start;
    while ((SDL_GetTicks() - start) / 1000.0f < duration) {
        Uint64 now = SDL_GetTicks();
        float deltaTime = (now - last) / 1000.0f;
        last = now;
        renderBattleScreen(battle, false);
        playerRecoverySprite.update(deltaTime);
        playerRecoverySprite.draw(renderer, playerX, playerY, -1);
        renderer.present();
        SDL_Delay(16);
    }
}

void Game::playSlashEffect(const Battle& battle) {
    if (!slashEffectSprite.isLoaded()) return;
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    const int enemySpriteSize = (battle.getEnemy().getDisplayName() == "Dragon") ? 200 : 128;
    const int effectSize = 160;
    int effectX = (w - enemySpriteSize - 60) + (enemySpriteSize - effectSize) / 2;
    int effectY = h / 2 - effectSize / 2;
    slashEffectSprite.resetAnimation();
    const float duration = 0.5f;
    Uint64 start = SDL_GetTicks();
    Uint64 last = start;
    while ((SDL_GetTicks() - start) / 1000.0f < duration) {
        Uint64 now = SDL_GetTicks();
        float deltaTime = (now - last) / 1000.0f;
        last = now;
        renderBattleScreen(battle);
        slashEffectSprite.update(deltaTime);
        slashEffectSprite.draw(renderer, effectX, effectY, -1);
        renderer.present();
        SDL_Delay(16);
    }
}

void Game::playMagicEffect(const Battle& battle) {
    if (!magicEffectTexture || magicEffectCellW <= 0 || magicEffectCellH <= 0) return;
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    const int enemySpriteSize = (battle.getEnemy().getDisplayName() == "Dragon") ? 200 : 128;
    const int effectSize = 160;
    int effectX = (w - enemySpriteSize - 60) + (enemySpriteSize - effectSize) / 2;
    int effectY = h / 2 - effectSize / 2;
    // 5,4,4,3 の行レイアウトで16コマ。フレームインデックス → (row, col)
    const int framesPerRow[] = { 5, 4, 4, 3 };
    const int totalFrames = 16;
    const float frameDuration = 0.055f;
    const float duration = totalFrames * frameDuration;
    Uint64 start = SDL_GetTicks();
    Uint64 last = start;
    float elapsed = 0.0f;
    while (elapsed < duration) {
        Uint64 now = SDL_GetTicks();
        float deltaTime = (now - last) / 1000.0f;
        last = now;
        elapsed += deltaTime;
        int frameIndex = static_cast<int>(elapsed / frameDuration);
        if (frameIndex >= totalFrames) frameIndex = totalFrames - 1;
        int row = 0, col = frameIndex;
        for (int r = 0; r < 4; r++) {
            if (col < framesPerRow[r]) { row = r; break; }
            col -= framesPerRow[r];
        }
        int srcX = col * magicEffectCellW;
        int srcY = row * magicEffectCellH;
        renderBattleScreen(battle);
        renderer.drawTextureRect(magicEffectTexture, effectX, effectY, srcX, srcY, magicEffectCellW, magicEffectCellH, effectSize, effectSize);
        renderer.present();
        SDL_Delay(16);
    }
}

void Game::playFlameAnimation(const Battle& battle) {
    if (!flameEffectSprite.isLoaded()) return;
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    const int enemySpriteSize = 200;  // ドラゴン時のみこの関数が呼ばれる
    const int flameSize = 200;
    int flameX = (w - enemySpriteSize - 60) + (enemySpriteSize - flameSize) / 2;
    flameX -= 130;  // 口の前あたりに（左へ大きくずらす）
    int flameY = h / 2 - flameSize / 2;
    flameY -= 35;  // 口の高さに合わせてやや上へ
    flameEffectSprite.resetAnimation();
    const float duration = 0.7f;
    Uint64 start = SDL_GetTicks();
    Uint64 last = start;
    while ((SDL_GetTicks() - start) / 1000.0f < duration) {
        Uint64 now = SDL_GetTicks();
        float deltaTime = (now - last) / 1000.0f;
        last = now;
        renderBattleScreen(battle);
        flameEffectSprite.update(deltaTime);
        flameEffectSprite.draw(renderer, flameX, flameY, -1);
        renderer.present();
        SDL_Delay(16);
    }
}

bool Game::showGameOverScreen() {
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    renderer.clear();
    renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, 255);
    if (gameoverTexture) {
        float tw = 0, th = 0;
        SDL_GetTextureSize(gameoverTexture, &tw, &th);
        int drawW = static_cast<int>(tw);
        int drawH = static_cast<int>(th);
        if (drawW > w || drawH > h) {
            float scale = std::min(static_cast<float>(w) / drawW, static_cast<float>(h) / drawH);
            drawW = static_cast<int>(tw * scale);
            drawH = static_cast<int>(th * scale);
        }
        int gx = (w - drawW) / 2;
        int gy = (h - drawH) / 2;
        renderer.drawUITexture(gameoverTexture, gx, gy, drawW, drawH);
    }
    renderer.present();
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) return false;
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.key;
                if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) return true;  // スタート画面へ
            }
        }
        SDL_Delay(16);
    }
}

void Game::renderGameClearScreen() {
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    renderer.clear();
    renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, 255);
    if (gameclearTexture) {
        float tw = 0, th = 0;
        SDL_GetTextureSize(gameclearTexture, &tw, &th);
        int drawW = static_cast<int>(tw);
        int drawH = static_cast<int>(th);
        if (drawW > w || drawH > h) {
            float scale = std::min(static_cast<float>(w) / drawW, static_cast<float>(h) / drawH);
            drawW = static_cast<int>(tw * scale);
            drawH = static_cast<int>(th * scale);
        }
        int gx = (w - drawW) / 2;
        int gy = (h - drawH) / 2;
        renderer.drawUITexture(gameclearTexture, gx, gy, drawW, drawH);
    }
}

bool Game::showGameClearScreen() {
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    renderer.clear();
    renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, 255);
    if (gameclearTexture) {
        float tw = 0, th = 0;
        SDL_GetTextureSize(gameclearTexture, &tw, &th);
        int drawW = static_cast<int>(tw);
        int drawH = static_cast<int>(th);
        if (drawW > w || drawH > h) {
            float scale = std::min(static_cast<float>(w) / drawW, static_cast<float>(h) / drawH);
            drawW = static_cast<int>(tw * scale);
            drawH = static_cast<int>(th * scale);
        }
        int gx = (w - drawW) / 2;
        int gy = (h - drawH) / 2;
        renderer.drawUITexture(gameclearTexture, gx, gy, drawW, drawH);
    }
    renderer.present();
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) return false;
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.key;
                if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) return true;
            }
        }
        SDL_Delay(16);
    }
}

void Game::showStatusScreen() {
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    
    const int panelW = 340;
    const int panelH = 380;
    int panelX = (w - panelW) / 2;
    int panelY = (h - panelH) / 2;
    
    const int pad = 20;
    const int lineH = 28;
    const int fontSize = 20;
    const int titleSize = 24;
    const int heroSize = 48;  // タイトル行の文字と同じくらいの大きさ
    const float statusDeltaTime = 0.016f;
    
    for (;;) {
        renderer.clear();
        // ステータス画面は画面座標で描画するためカメラをリセット（スプライトが drawTextureFrame で描かれるため必須）
        renderer.setCamera(0, 0);
        // 不透明の暗い背景（チカチカ防止）
        renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, 255);
        
        // ステータスパネル
        renderer.drawUIFillRect(panelX, panelY, panelW, panelH, 20, 25, 45, 245);
        renderer.drawUIRect(panelX, panelY, panelW, panelH, 180, 180, 200, 255);
        renderer.drawUIRect(panelX + 2, panelY + 2, panelW - 4, panelH - 4, 60, 70, 100, 255);
        
        int tx = panelX + pad;
        int ty = panelY + pad;
        
        auto drawLine = [&](const std::string& s, int sz, int r, int g, int b) {
            if (TextRenderer::isReady()) {
                SDL_Texture* tex = TextRenderer::createTexture(s, sz, r, g, b);
                if (tex) {
                    float tw = 0, th = 0;
                    SDL_GetTextureSize(tex, &tw, &th);
                    renderer.drawUITexture(tex, tx, ty, static_cast<int>(tw), static_cast<int>(th));
                    SDL_DestroyTexture(tex);
                }
            }
            ty += lineH;
        };
        
        // タイトル行：左にテキスト、右（赤丸エリア）に player B.png のループ歩行アニメ
        std::string title = player.getFullName() + " のステータス";
        if (playerSpriteB.isLoaded()) {
            playerSpriteB.setLooping(true);
            playerSpriteB.update(statusDeltaTime);
            playerSpriteB.setDrawSize(heroSize, heroSize);
            int heroX = panelX + panelW - pad - heroSize;
            int heroY = panelY + pad + (lineH - heroSize) / 2;  // タイトル行の高さに合わせて中央寄せ
            playerSpriteB.draw(renderer, heroX, heroY, -1);
            playerSpriteB.setDrawSize(48, 48);
        }
        drawLine(title, titleSize, 255, 255, 255);
        ty += 6;
        
        // 区切り線はパネル内に収める（はみ出し防止）
        const int lineWidth = panelW - 2 * pad;
        renderer.drawUIFillRect(panelX + pad, ty, lineWidth, 2, 160, 170, 200, 255);
        ty += lineH;
        
        tx = panelX + pad;  // 以下は左揃え
        drawLine("レベル: " + std::to_string(player.getLevel()), fontSize, 255, 255, 255);
        drawLine("HP: " + std::to_string(player.getHp()) + " / " + std::to_string(player.getMaxHp()), fontSize, 255, 120, 120);
        drawLine("MP: " + std::to_string(player.getMp()) + " / " + std::to_string(player.getMaxMp()), fontSize, 120, 180, 255);
        drawLine("攻撃力: " + std::to_string(player.getAttack()), fontSize, 255, 255, 255);
        drawLine("守備力: " + std::to_string(player.getDefense()), fontSize, 255, 255, 255);
        drawLine("経験値: " + std::to_string(player.getExp()) + " / " + std::to_string(player.getExpToNextLevel()), fontSize, 180, 255, 180);
        drawLine("ゴールド: " + std::to_string(player.getGold()) + " G", fontSize, 255, 220, 120);
        drawLine("勝利数: " + std::to_string(player.getTotalBattlesWon()) + " 戦", fontSize, 255, 255, 255);
        drawLine("回復薬: " + std::to_string(player.getRecoveryItemCount()) + " 個", fontSize, 255, 240, 200);
        drawLine("魔力薬: " + std::to_string(player.getManaItemCount()) + " 個", fontSize, 200, 220, 255);
        ty += 8;
        drawLine("[ I または ESC ] で閉じる", 16, 180, 190, 210);
        
        renderer.present();
        
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                gameOver = true;
                return;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.key;
                if (k == SDLK_ESCAPE || k == 'i' || k == 'I') return;
            }
        }
        SDL_Delay(16);
    }
}

void Game::showShopScreen() {
    const int RECOVERY_PRICE = 50;
    const int MANA_PRICE = 50;
    const int REST_PRICE = 10;   // ベッドで休む：10Gで全回復
    const int LUCKY_POTION_PRICE = 500;  // ラッキーポーション（クリティカル率1.2倍）
    const int LUCKY_POTION_CHANCE = 15;  // ショップに並ぶ確率（%）
    bool showLuckyPotion = (rand() % 100 < LUCKY_POTION_CHANCE) && !player.hasLuckyPotionBuffActive();
    int selectedIndex = 0;

    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    const int panelW = 400;
    const int panelH = showLuckyPotion ? 380 : 340;
    int panelX = (w - panelW) / 2;
    int panelY = (h - panelH) / 2;
    const int pad = 24;
    const int lineH = 32;
    const int fontSize = 20;
    const int titleSize = 26;
    const int boxH = 44;
    const int gap = 12;

    for (;;) {
        renderer.clear();
        renderer.setCamera(0, 0);
        renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, 255);
        renderer.drawUIFillRect(panelX, panelY, panelW, panelH, 35, 30, 55, 250);
        renderer.drawUIRect(panelX, panelY, panelW, panelH, 180, 150, 100, 255);

        int ty = panelY + pad;
        if (TextRenderer::isReady()) {
            SDL_Texture* titleTex = TextRenderer::createTexture("ショップ", titleSize, 255, 220, 150);
            if (titleTex) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(titleTex, &tw, &th);
                renderer.drawUITexture(titleTex, panelX + (panelW - static_cast<int>(tw)) / 2, ty, static_cast<int>(tw), static_cast<int>(th));
                SDL_DestroyTexture(titleTex);
            }
        }
        ty += lineH + 12;

        std::string goldStr = "所持金: " + std::to_string(player.getGold()) + " G";
        if (TextRenderer::isReady()) {
            SDL_Texture* gTex = TextRenderer::createTexture(goldStr, fontSize, 255, 220, 100);
            if (gTex) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(gTex, &tw, &th);
                renderer.drawUITexture(gTex, panelX + pad, ty, static_cast<int>(tw), static_cast<int>(th));
                SDL_DestroyTexture(gTex);
            }
        }
        ty += lineH + 16;

        int numChoices = showLuckyPotion ? 5 : 4;
        if (selectedIndex >= numChoices) selectedIndex = numChoices - 1;
        int boxY = ty;
        std::vector<std::string> lines;
        lines.push_back("回復薬 (" + std::to_string(RECOVERY_PRICE) + "G) 所持: " + std::to_string(player.getRecoveryItemCount()) + "個");
        lines.push_back("魔力薬 (" + std::to_string(MANA_PRICE) + "G) 所持: " + std::to_string(player.getManaItemCount()) + "個");
        lines.push_back("ベッドで休む (" + std::to_string(REST_PRICE) + "G) … HP/MP全回復");
        if (showLuckyPotion)
            lines.push_back("ラッキーポーション (" + std::to_string(LUCKY_POTION_PRICE) + "G) … クリティカル率1.2倍");
        lines.push_back("やめる");
        for (int i = 0; i < numChoices; i++) {
            int by = boxY + i * (boxH + gap);
            bool sel = (i == selectedIndex);
            renderer.drawUIFillRect(panelX + pad, by, panelW - pad * 2, boxH, sel ? 70 : 45, sel ? 55 : 35, sel ? 90 : 70, 255);
            renderer.drawUIRect(panelX + pad, by, panelW - pad * 2, boxH, 180, 150, 100, 255);
                if (TextRenderer::isReady()) {
                SDL_Texture* t = TextRenderer::createTexture(lines[static_cast<size_t>(i)], fontSize, 255, 255, 255);
                if (t) {
                    float tw = 0, th = 0;
                    SDL_GetTextureSize(t, &tw, &th);
                    renderer.drawUITexture(t, panelX + pad + 12, by + (boxH - static_cast<int>(th)) / 2, static_cast<int>(tw), static_cast<int>(th));
                    SDL_DestroyTexture(t);
                }
            }
        }
        ty += numChoices * (boxH + gap) + 8;
        if (TextRenderer::isReady()) {
            std::string hintStr = showLuckyPotion ? "[ 1～5 または 矢印+Enter ] [ ESCで閉じる ]" : "[ 1～4 または 矢印+Enter ] [ ESCで閉じる ]";
            SDL_Texture* hint = TextRenderer::createTexture(hintStr, 14, 180, 180, 180);
            if (hint) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(hint, &tw, &th);
                renderer.drawUITexture(hint, panelX + (panelW - static_cast<int>(tw)) / 2, panelY + panelH - 28, static_cast<int>(tw), static_cast<int>(th));
                SDL_DestroyTexture(hint);
            }
        }

        renderer.present();

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                gameOver = true;
                return;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.key;
                if (k == SDLK_ESCAPE) return;
                if (k == SDLK_1 || k == '1') selectedIndex = 0;
                else if (k == SDLK_2 || k == '2') selectedIndex = 1;
                else if (k == SDLK_3 || k == '3') selectedIndex = 2;
                else if (k == SDLK_4 || k == '4') selectedIndex = 3;  // 4番 = ラッキー(5項目時) or やめる(4項目時)
                else if (k == SDLK_5 || k == '5') { if (showLuckyPotion) selectedIndex = 4; }
                else if (k == SDLK_UP || k == 'w' || k == 'W') selectedIndex = (selectedIndex - 1 + numChoices) % numChoices;
                else if (k == SDLK_DOWN || k == 's' || k == 'S') selectedIndex = (selectedIndex + 1) % numChoices;
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    if (selectedIndex == numChoices - 1) return;  // やめる
                    if (selectedIndex == 0) {
                        if (player.spendGold(RECOVERY_PRICE)) {
                            player.addRecoveryItem(1);
                            fieldLog.push_back(">>> 回復薬を購入した！");
                        } else {
                            fieldLog.push_back(">>> ゴールドが足りません");
                        }
                    } else if (selectedIndex == 1) {
                        if (player.spendGold(MANA_PRICE)) {
                            player.addManaItem(1);
                            fieldLog.push_back(">>> 魔力薬を購入した！");
                        } else {
                            fieldLog.push_back(">>> ゴールドが足りません");
                        }
                    } else if (selectedIndex == 2) {
                        if (player.spendGold(REST_PRICE)) {
                            player.fullRestore();
                            fieldLog.push_back(">>> ベッドで休んで回復した！");
                        } else {
                            fieldLog.push_back(">>> ゴールドが足りません");
                        }
                    } else if (selectedIndex == 3 && showLuckyPotion) {
                        if (player.spendGold(LUCKY_POTION_PRICE)) {
                            player.setLuckyPotionBuff();
                            fieldLog.push_back(">>> ラッキーポーションを飲んだ！ クリティカル率が1.2倍になった！");
                            showLuckyPotion = false;  // 効果は1回のみ、メニューから消す（次回描画で4項目に）
                        } else {
                            fieldLog.push_back(">>> ゴールドが足りません");
                        }
                    }
                }
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.down) {
                SDL_ConvertEventToRenderCoordinates(renderer.getSDLRenderer(), &e);
                float my = e.button.y;
                for (int i = 0; i < numChoices; i++) {
                    int by = boxY + i * (boxH + gap);
                    if (my >= static_cast<float>(by) && my < static_cast<float>(by + boxH)) {
                        if (i == numChoices - 1) return;  // やめる
                        if (i == 0) {
                            if (player.spendGold(RECOVERY_PRICE)) {
                                player.addRecoveryItem(1);
                                fieldLog.push_back(">>> 回復薬を購入した！");
                            } else {
                                fieldLog.push_back(">>> ゴールドが足りません");
                            }
                        } else if (i == 1) {
                            if (player.spendGold(MANA_PRICE)) {
                                player.addManaItem(1);
                                fieldLog.push_back(">>> 魔力薬を購入した！");
                            } else {
                                fieldLog.push_back(">>> ゴールドが足りません");
                            }
                        } else if (i == 2) {
                            if (player.spendGold(REST_PRICE)) {
                                player.fullRestore();
                                fieldLog.push_back(">>> ベッドで休んで回復した！");
                            } else {
                                fieldLog.push_back(">>> ゴールドが足りません");
                            }
                        } else if (i == 3 && showLuckyPotion) {
                            if (player.spendGold(LUCKY_POTION_PRICE)) {
                                player.setLuckyPotionBuff();
                                fieldLog.push_back(">>> ラッキーポーションを飲んだ！ クリティカル率が1.2倍になった！");
                                showLuckyPotion = false;
                            } else {
                                fieldLog.push_back(">>> ゴールドが足りません");
                            }
                        }
                        break;
                    }
                }
            }
        }
        SDL_Delay(16);
    }
}

void Game::handleHouse1RandomEvent() {
    // 家（house1）に立ち寄ったときのランダムイベント
    int r = rand() % 100;
    if (r < 40) {
        player.fullRestore();
        fieldLog.push_back(">>> 住人が手当てしてくれた！ HP/MPが全回復した！");
    } else if (r < 70) {
        player.addRecoveryItem(1);
        fieldLog.push_back(">>> 住人が回復薬をくれた！");
    } else {
        player.addManaItem(1);
        fieldLog.push_back(">>> 住人が魔力薬をくれた！");
    }
}

void Game::resetForNewGame() {
    gameOver = false;
    dragonsDefeated = 0;
    gameClearShownInBattle = false;
    fieldLog.clear();
    player.resetToInitialState();
    map = Map();
    map.initializeTextures(renderer);
    std::vector<std::string> itemPaths = {
        "asset/Item/Item_UI.png", "asset/item/Item_UI.png",
        "../../asset/Item/Item_UI.png", "../../asset/item/Item_UI.png"
    };
#ifdef _WIN32
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH)) {
        std::string dir(exePath);
        size_t last = dir.find_last_of("\\/");
        if (last != std::string::npos) dir.resize(last + 1);
        itemPaths.push_back(dir + "asset\\Item\\Item_UI.png");
        itemPaths.push_back(dir + "asset\\item\\Item_UI.png");
        itemPaths.push_back(dir + "..\\..\\asset\\Item\\Item_UI.png");
        itemPaths.push_back(dir + "..\\..\\asset\\item\\Item_UI.png");
        itemPaths.push_back(dir + "..\\asset\\Item\\Item_UI.png");
        itemPaths.push_back(dir + "..\\asset\\item\\Item_UI.png");
    }
#endif
    map.tryLoadItemSpriteFromPaths(renderer, itemPaths);
    currentArea = 1;
    battlesWon = 0;
    stepsSinceLastEncounter = 0;
    int ts = renderer.getTileSize();
    displayPlayerPixelX = static_cast<float>(map.getPlayerX() * ts);
    displayPlayerPixelY = static_cast<float>(map.getPlayerY() * ts);
    playerFacingDirection = Direction::DOWN;
    clearEnemyTexture();
}

bool Game::showDragonBossConfirmDialog() {
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    const int panelW = 520;
    const int panelH = 180;
    const int panelX = (w - panelW) / 2;
    const int panelY = (h - panelH) / 2 - 40;
    const int buttonW = 140;
    const int buttonH = 44;
    const int gap = 24;
    const int buttonTotalW = 2 * buttonW + gap;
    const int buttonStartX = (w - buttonTotalW) / 2;
    const int buttonY = panelY + panelH - buttonH - 24;
    const int yesX = buttonStartX;
    const int noX = buttonStartX + buttonW + gap;

    for (;;) {
        renderer.clear();
        // 不透明の暗い背景（チカチカ防止）
        renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, 255);
        // パネル
        renderer.drawUIFillRect(panelX, panelY, panelW, panelH, 40, 35, 60, 245);
        renderer.drawUIRect(panelX, panelY, panelW, panelH, 180, 150, 80, 255);
        // メッセージ
        const std::string msg = "レベルの高いボス戦ですが挑戦しますか？";
        if (TextRenderer::isReady()) {
            SDL_Texture* tex = TextRenderer::createTexture(msg, 26, 255, 240, 220);
            if (tex) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(tex, &tw, &th);
                int tx = (w - static_cast<int>(tw)) / 2;
                int ty = panelY + 28;
                renderer.drawUITexture(tex, tx, ty, static_cast<int>(tw), static_cast<int>(th));
                SDL_DestroyTexture(tex);
            }
        }
        // はい・いいえボタン
        renderer.drawUIFillRect(yesX, buttonY, buttonW, buttonH, 60, 80, 120, 255);
        renderer.drawUIRect(yesX, buttonY, buttonW, buttonH, 180, 150, 80, 255);
        renderer.drawUIFillRect(noX, buttonY, buttonW, buttonH, 80, 50, 50, 255);
        renderer.drawUIRect(noX, buttonY, buttonW, buttonH, 180, 150, 80, 255);
        if (TextRenderer::isReady()) {
            SDL_Texture* tYes = TextRenderer::createTexture("はい", 22, 255, 255, 255);
            if (tYes) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(tYes, &tw, &th);
                renderer.drawUITexture(tYes, yesX + (buttonW - static_cast<int>(tw)) / 2, buttonY + (buttonH - static_cast<int>(th)) / 2, static_cast<int>(tw), static_cast<int>(th));
                SDL_DestroyTexture(tYes);
            }
            SDL_Texture* tNo = TextRenderer::createTexture("いいえ", 22, 255, 255, 255);
            if (tNo) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(tNo, &tw, &th);
                renderer.drawUITexture(tNo, noX + (buttonW - static_cast<int>(tw)) / 2, buttonY + (buttonH - static_cast<int>(th)) / 2, static_cast<int>(tw), static_cast<int>(th));
                SDL_DestroyTexture(tNo);
            }
        }
        renderer.present();

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                gameOver = true;
                return false;
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.down) {
                SDL_ConvertEventToRenderCoordinates(renderer.getSDLRenderer(), &e);
                float mx = e.button.x;
                float my = e.button.y;
                if (my >= static_cast<float>(buttonY) && my < static_cast<float>(buttonY + buttonH)) {
                    if (mx >= static_cast<float>(yesX) && mx < static_cast<float>(yesX + buttonW))
                        return true;
                    if (mx >= static_cast<float>(noX) && mx < static_cast<float>(noX + buttonW))
                        return false;
                }
            }
        }
        SDL_Delay(16);
    }
}

void Game::handleDragonBattle() {
    // 1回目: Lv10ボス（HP380, 攻撃48, 守備26） / 2回目: Lv20ボス（HP750, 攻撃70, 守備40）
    Enemy dragon = (dragonsDefeated >= 1)
        ? Enemy("ドラゴン", "Dragon", 20, 750, 70, 40)
        : Enemy("ドラゴン", "Dragon", 10, 380, 48, 26);
    Battle battle(player, dragon);
    loadEnemyTextureForBattle(dragon.getDisplayName());
    battleLog.clear();
    battleLog.push_back(">>> " + dragon.getName() + "があらわれた！");
    battleLog.push_back(player.getBattleCryMessage());
    battle.setLogSink([this](const std::string& msg) { battleLog.push_back(msg); });
    battle.setBeforeEnemyTurnCallback([this, &battle]() { playFlameAnimation(battle); });
    battle.setOnEnemyDamagedCallback([this]() { enemyDamageFlashUntil = SDL_GetTicks() + 350; });
    while (!battle.isBattleEnded()) {
        renderBattleScreen(battle);
        renderer.present();
        BattleCommand cmd = getBattleCommandFromSDL();
        int hpBefore = player.getHp();
        if (cmd == BattleCommand::ATTACK) {
            playAttackAnimation(battle);
            playSlashEffect(battle);
            battle.executeTurn(BattleCommand::ATTACK);
        } else if (cmd == BattleCommand::MAGIC) {
            const int magicCost = 10;
            if (player.getMp() >= magicCost)
                playMagicEffect(battle);
            battle.executeTurn(BattleCommand::MAGIC);
        } else if (cmd == BattleCommand::ITEM) {
            int itemChoice = getItemChoiceFromSDL(battle);
            if (itemChoice == 2)
                continue;
            playRecoveryAnimation(battle);
            if (itemChoice == 0)
                battle.executeTurn(BattleCommand::ITEM_RECOVERY);
            else
                battle.executeTurn(BattleCommand::ITEM_MANA);
        } else {
            battle.executeTurn(BattleCommand::RUN);
        }
        if (player.getHp() < hpBefore)
            playDamageAnimation(battle);
    }
    if (battle.getPlayerWon()) {
        battleLog.push_back("");
        battleLog.push_back(">>> [ Enterでマップに戻る ]");
        const float fadeDuration = 0.9f;
        Uint64 fadeStart = SDL_GetTicks();
        while ((SDL_GetTicks() - fadeStart) / 1000.0f < fadeDuration) {
            float t = (SDL_GetTicks() - fadeStart) / 1000.0f / fadeDuration;
            if (t > 1.0f) t = 1.0f;
            int alpha = 255 - static_cast<int>(t * 255);
            if (alpha < 0) alpha = 0;
            renderBattleScreen(battle, true, alpha);
            renderer.present();
            SDL_Delay(16);
        }
        bool waitForEnter = true;
        while (waitForEnter) {
            renderBattleScreen(battle, true, 0);
            renderer.present();
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT) { gameOver = true; waitForEnter = false; break; }
                if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                    if (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER) { waitForEnter = false; break; }
                }
            }
            SDL_Delay(16);
        }
        battlesWon++;
        dragonsDefeated++;
        // 2体目（Lv20ドラゴン）撃破時のみ：フェードアウト→フェードインでクリア画面へ
        if (dragonsDefeated >= 2) {
            int w = renderer.getScreenWidth();
            int h = renderer.getScreenHeight();
            const float fadeDuration = 0.6f;
            Uint64 fadeStart = SDL_GetTicks();
            // フェードアウト（戦闘画面 → 黒）
            while ((SDL_GetTicks() - fadeStart) / 1000.0f < fadeDuration) {
                float t = (SDL_GetTicks() - fadeStart) / 1000.0f / fadeDuration;
                if (t > 1.0f) t = 1.0f;
                int alpha = static_cast<int>(t * 255);
                if (alpha > 255) alpha = 255;
                renderBattleScreen(battle, true, 0);
                renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, alpha);
                renderer.present();
                SDL_Delay(16);
            }
            fadeStart = SDL_GetTicks();
            // フェードイン（黒 → クリア画面）
            while ((SDL_GetTicks() - fadeStart) / 1000.0f < fadeDuration) {
                float t = (SDL_GetTicks() - fadeStart) / 1000.0f / fadeDuration;
                if (t > 1.0f) t = 1.0f;
                int alpha = 255 - static_cast<int>(t * 255);
                if (alpha < 0) alpha = 0;
                renderGameClearScreen();
                renderer.drawUIFillRect(0, 0, w, h, 0, 0, 0, alpha);
                renderer.present();
                SDL_Delay(16);
            }
            gameClearShownInBattle = true;
            showGameClearScreen();
            gameOver = true;
        }
    }
    if (!player.isAlive())
        gameOver = true;
    clearEnemyTexture();
}

BattleCommand Game::getBattleCommandFromSDL() {
    const int menuBoxW = 140;
    const int menuBoxH = 44;
    const int gap = 16;
    const int menuTotalW = 4 * menuBoxW + 3 * gap;
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    int menuY = h - 72;
    int menuStartX = (w - menuTotalW) / 2;

    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                gameOver = true;
                return BattleCommand::RUN;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.key;
                if (k == SDLK_1 || k == '1') return BattleCommand::ATTACK;
                if (k == SDLK_2 || k == '2') return BattleCommand::MAGIC;
                if (k == SDLK_3 || k == '3') return BattleCommand::ITEM;
                if (k == SDLK_4 || k == '4') return BattleCommand::RUN;
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.down) {
                SDL_ConvertEventToRenderCoordinates(renderer.getSDLRenderer(), &e);
                float mx = e.button.x;
                float my = e.button.y;
                if (my >= static_cast<float>(menuY) && my < static_cast<float>(menuY + menuBoxH)) {
                    for (int i = 0; i < 4; i++) {
                        int boxLeft = menuStartX + i * (menuBoxW + gap);
                        int boxRight = boxLeft + menuBoxW;
                        if (mx >= static_cast<float>(boxLeft) && mx < static_cast<float>(boxRight)) {
                            return static_cast<BattleCommand>(i + 1);
                        }
                    }
                }
            }
        }
        SDL_Delay(16);
    }
}

int Game::getItemChoiceFromSDL(const Battle& battle) {
    const int menuBoxW = 220;
    const int menuBoxH = 44;
    const int gap = 12;
    const int numItems = 3;
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    int menuY = h - 72;
    int menuTotalW = numItems * menuBoxW + (numItems - 1) * gap;
    int menuStartX = (w - menuTotalW) / 2;
    int selectedIndex = 0;

    for (;;) {
        renderBattleScreen(battle);
        for (int i = 0; i < numItems; i++) {
            int mx = menuStartX + i * (menuBoxW + gap);
            bool selected = (i == selectedIndex);
            renderer.drawUIFillRect(mx, menuY, menuBoxW, menuBoxH,
                selected ? 70 : 40, selected ? 60 : 35, selected ? 100 : 70, 255);
            renderer.drawUIRect(mx, menuY, menuBoxW, menuBoxH, 180, 150, 80, 255);
            std::string label;
            if (i == 0) label = "1. 回復薬 (" + std::to_string(player.getRecoveryItemCount()) + ")";
            else if (i == 1) label = "2. 魔力薬 (" + std::to_string(player.getManaItemCount()) + ")";
            else label = "3. やめる";
            if (TextRenderer::isReady()) {
                SDL_Texture* tex = TextRenderer::createTexture(label, 20, 255, 240, 220);
                if (tex) {
                    float tw = 0, th = 0;
                    SDL_GetTextureSize(tex, &tw, &th);
                    int tx = mx + (menuBoxW - static_cast<int>(tw)) / 2;
                    int ty = menuY + (menuBoxH - static_cast<int>(th)) / 2;
                    renderer.drawUITexture(tex, tx, ty, static_cast<int>(tw), static_cast<int>(th));
                    SDL_DestroyTexture(tex);
                }
            } else {
                drawTitleString(renderer, mx + 8, menuY + (menuBoxH - FONT_H * 2) / 2, 2, label.c_str(), 255, 240, 220);
            }
        }
        renderer.present();

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                gameOver = true;
                return 2;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.key;
                if (k == SDLK_1 || k == '1') return 0;
                if (k == SDLK_2 || k == '2') return 1;
                if (k == SDLK_3 || k == '3') return 2;
                if (k == SDLK_UP || k == 'w' || k == 'W') {
                    selectedIndex = (selectedIndex - 1 + numItems) % numItems;
                } else if (k == SDLK_DOWN || k == 's' || k == 'S') {
                    selectedIndex = (selectedIndex + 1) % numItems;
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    return selectedIndex;
                } else if (k == SDLK_ESCAPE) {
                    return 2;
                }
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.down) {
                SDL_ConvertEventToRenderCoordinates(renderer.getSDLRenderer(), &e);
                float mx = e.button.x;
                float my = e.button.y;
                if (my >= static_cast<float>(menuY) && my < static_cast<float>(menuY + menuBoxH)) {
                    for (int i = 0; i < numItems; i++) {
                        int boxLeft = menuStartX + i * (menuBoxW + gap);
                        int boxRight = boxLeft + menuBoxW;
                        if (mx >= static_cast<float>(boxLeft) && mx < static_cast<float>(boxRight))
                            return i;
                    }
                }
            }
        }
        SDL_Delay(16);
    }
}

void Game::renderGame(float deltaTime) {
    renderer.clear();
    
    int tileSize = renderer.getTileSize();
    // カメラを補間されたプレイヤー位置に設定（滑らかに追従）
    int cameraX = static_cast<int>(displayPlayerPixelX) - renderer.getScreenWidth() / 2;
    int cameraY = static_cast<int>(displayPlayerPixelY) - renderer.getScreenHeight() / 2;
    renderer.setCamera(cameraX, cameraY);
    
    // マップ上のアイテムアニメーションを更新してからマップ描画
    map.updateItemAnimation(deltaTime);
    map.displayGraphical(renderer);
    
    // 止まっている時は1フレーム目を表示（補間が目標にほぼ着いたら「止まってる」とみなす）
    float targetX = static_cast<float>(map.getPlayerX() * tileSize);
    float targetY = static_cast<float>(map.getPlayerY() * tileSize);
    bool isIdle = (std::abs(displayPlayerPixelX - targetX) < 1.0f && std::abs(displayPlayerPixelY - targetY) < 1.0f);
    int idleFrame = isIdle ? 0 : -1;
    
    const int playerDrawSize = 48;
    const int playerOffset = (playerDrawSize - tileSize) / 2;
    int playerDrawX = static_cast<int>(displayPlayerPixelX) - playerOffset;
    int playerDrawY = static_cast<int>(displayPlayerPixelY) - playerOffset;
    bool drawn = false;
    switch (playerFacingDirection) {
        case Direction::UP:   if (playerSpriteF.isLoaded()) { playerSpriteF.draw(renderer, playerDrawX, playerDrawY, idleFrame); drawn = true; } break;
        case Direction::DOWN: if (playerSpriteB.isLoaded()) { playerSpriteB.draw(renderer, playerDrawX, playerDrawY, idleFrame); drawn = true; } break;
        case Direction::RIGHT: if (playerSpriteR.isLoaded()) { playerSpriteR.draw(renderer, playerDrawX, playerDrawY, idleFrame); drawn = true; } break;
        case Direction::LEFT:  if (playerSpriteL.isLoaded()) { playerSpriteL.draw(renderer, playerDrawX, playerDrawY, idleFrame); drawn = true; } break;
        default:              if (playerSpriteB.isLoaded()) { playerSpriteB.draw(renderer, playerDrawX, playerDrawY, idleFrame); drawn = true; } break;
    }
    if (!drawn) {
        renderer.drawFillRect(playerDrawX + 2, playerDrawY + 2, playerDrawSize - 4, playerDrawSize - 4, 255, 200, 0, 255);
    }
    
    // UIを描画
    displayGameInfoGraphical();
    
    renderer.present();
}

void Game::displayGameInfoGraphical() {
    int w = renderer.getScreenWidth();
    int h = renderer.getScreenHeight();
    
    // 左上：ステータスパネル
    int uiY = 10;
    int uiHeight = 140;
    renderer.drawUIFillRect(10, uiY, 320, uiHeight, 0, 0, 0, 200); // 半透明の黒
    renderer.drawUIRect(10, uiY, 320, uiHeight, 255, 255, 255, 255);
    
    // 勇者名とレベル（HPバー上の空白に表示。レベルに応じて名前をきらきら、Lv10で最大）
    int barX = 20;
    int nameY = uiY + 8;
    const int nameLevelGap = 12;  // 名前とレベルの間隔
    float levelFactor = std::min(1.0f, player.getLevel() / 10.0f);
    float phase = (std::sin(SDL_GetTicks() / 400.0) + 1.0f) * 0.5f;
    int nameR = std::min(255, 255 + static_cast<int>(20 * levelFactor * phase));
    int nameG = std::min(255, 235 + static_cast<int>(20 * levelFactor * phase));
    int nameB = std::min(255, 200 + static_cast<int>(55 * levelFactor * phase));
    if (TextRenderer::isReady()) {
        int nameW = 0;
        SDL_Texture* nameTex = TextRenderer::createTexture(player.getName(), 24, nameR, nameG, nameB);
        if (nameTex) {
            float tw = 0, th = 0;
            SDL_GetTextureSize(nameTex, &tw, &th);
            nameW = static_cast<int>(tw);
            renderer.drawUITexture(nameTex, barX, nameY, nameW, static_cast<int>(th));
            SDL_DestroyTexture(nameTex);
        }
        std::string levelStr = "Lv." + std::to_string(player.getLevel());
        SDL_Texture* lvTex = TextRenderer::createTexture(levelStr, 20, 220, 220, 255);
        if (lvTex) {
            float tw = 0, th = 0;
            SDL_GetTextureSize(lvTex, &tw, &th);
            renderer.drawUITexture(lvTex, barX + nameW + nameLevelGap, nameY + 2, static_cast<int>(tw), static_cast<int>(th));
            SDL_DestroyTexture(lvTex);
        }
    }
    
    // HPバー
    int barY = uiY + 40;
    int barWidth = 300;
    int barHeight = 25;
    
    // HPバーの背景
    renderer.drawUIFillRect(barX, barY, barWidth, barHeight, 50, 0, 0, 255);
    
    // HPバーの現在値
    float hpRatio = static_cast<float>(player.getHp()) / static_cast<float>(player.getMaxHp());
    int hpWidth = static_cast<int>(barWidth * hpRatio);
    if (hpWidth > 0) {
        renderer.drawUIFillRect(barX, barY, hpWidth, barHeight, 255, 0, 0, 255);
    }
    
    // HPバーの枠
    renderer.drawUIRect(barX, barY, barWidth, barHeight, 255, 255, 255, 255);
    
    // MPバー
    barY += 35;
    renderer.drawUIFillRect(barX, barY, barWidth, barHeight, 0, 0, 50, 255);
    
    float mpRatio = static_cast<float>(player.getMp()) / static_cast<float>(player.getMaxMp());
    int mpWidth = static_cast<int>(barWidth * mpRatio);
    if (mpWidth > 0) {
        renderer.drawUIFillRect(barX, barY, mpWidth, barHeight, 0, 150, 255, 255);
    }
    
    // MPバーの枠
    renderer.drawUIRect(barX, barY, barWidth, barHeight, 255, 255, 255, 255);
    
    // 経験値ゲージ（緑）
    barY += 35;
    renderer.drawUIFillRect(barX, barY, barWidth, 25, 20, 40, 20, 255);
    int expToNext = player.getExpToNextLevel();
    if (expToNext > 0) {
        float expRatio = static_cast<float>(player.getExp()) / static_cast<float>(expToNext);
        int expW = static_cast<int>(barWidth * expRatio);
        if (expW > 0) {
            renderer.drawUIFillRect(barX, barY, expW, 25, 50, 200, 80, 255);
        }
    }
    renderer.drawUIRect(barX, barY, barWidth, 25, 255, 255, 255, 255);
    
    // 右下：デバッグコンソールウィンドウ（displayGameInfo と同等の全内容）
    const int textBoxW = 380;
    const int textBoxH = 280;
    const int textPad = 12;
    int textBoxX = w - textBoxW - 16;
    int textBoxY = h - textBoxH - 16;
    renderer.drawUIFillRect(textBoxX, textBoxY, textBoxW, textBoxH, 0, 0, 0, 200);
    renderer.drawUIRect(textBoxX, textBoxY, textBoxW, textBoxH, 255, 255, 255, 255);
    int tx = textBoxX + textPad;
    int ty = textBoxY + textPad;
    const int lineH = 20;
    const int fontSize = 16;
    auto drawLine = [&](const std::string& s, int r, int g, int b) {
        if (TextRenderer::isReady()) {
            SDL_Texture* tex = TextRenderer::createTexture(s, fontSize, r, g, b);
            if (tex) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(tex, &tw, &th);
                renderer.drawUITexture(tex, tx, ty, static_cast<int>(tw), static_cast<int>(th));
                SDL_DestroyTexture(tex);
            }
        } else {
            drawTitleString(renderer, tx, ty, 2, s.c_str(), r, g, b);
        }
        ty += lineH;
    };
    drawLine("========================================", 180, 180, 180);
    drawLine("  エリア: " + std::to_string(currentArea) + "  |  勝利: " + std::to_string(battlesWon) + "戦", 255, 255, 255);
    drawLine("========================================", 180, 180, 180);
    drawLine(player.getFullName() + " Lv." + std::to_string(player.getLevel()), nameR, nameG, nameB);
    // HP・MPは数値のみ
    {
        std::string hpStr = "HP: " + std::to_string(player.getHp()) + "/" + std::to_string(player.getMaxHp());
        if (player.getHp() < player.getMaxHp() * 0.25f) hpStr += " (危険！)";
        else if (player.getHp() < player.getMaxHp() * 0.5f) hpStr += " (注意)";
        drawLine(hpStr, 255, 255, 255);
    }
    drawLine("MP: " + std::to_string(player.getMp()) + "/" + std::to_string(player.getMaxMp()), 255, 255, 255);
    drawLine("========================================", 180, 180, 180);
    drawLine("操作: [WASD/矢印]移動  [I]ステータス  [Q/ESC]終了", 220, 220, 220);
    drawLine("ヒント: 城に触れるとボス戦  |  ショップ=購入  |  マスのアイテムは自動取得", 200, 200, 200);
    // フィールドログ（直近4行）
    const int maxLogLines = 4;
    int startIdx = fieldLog.size() > static_cast<size_t>(maxLogLines) ? static_cast<int>(fieldLog.size()) - maxLogLines : 0;
    for (int i = 0; i < maxLogLines && (startIdx + i) < static_cast<int>(fieldLog.size()); i++) {
        drawLine(fieldLog[startIdx + i], 255, 240, 180);
    }
}
