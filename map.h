#ifndef MAP_H
#define MAP_H

#include <vector>
#include <utility>
#include <string>
#include "renderer.h"
#include "sprite.h"

#ifdef _WIN32
#include <SDL3/SDL.h>
#else
#include <SDL3/SDL.h>
#endif

// タイル種別（今後の変更時：ショップ＝house2 / 家＝house1 / 城＝bosscastle）
enum class TileType {
    GRASS = 0,    // 草原 (grass.png) '.'
    DIRT = 1,     // 土 (dirt.png) ','
    WATER = 2,    // 水 (water.png) '~'
    TREE = 3,     // 木 (tree.png) 'T'
    REDTREE = 4,  // 赤い木 (redtree.png) 'R'
    BUSH = 5,     // 茂み (bush.png) 'B'
    ROCK = 6,     // 岩 (rock.png) '^'
    BRIDGE = 7,   // 橋 (bridge.png) '='
    HOUSE = 8,       // 家 (house1.png) … ランダムイベント
    SHOP = 9,        // ショップ (house2.png) … 購入・ベッド休憩
    BOSS_CASTLE = 10 // 城 (bosscastle.png) … ボス戦
};

// マップ上の拾得アイテムの種類（回復薬・魔力薬・研究の書）
enum class MapItemType {
    RECOVERY,       // 回復薬（HP回復）
    MANA,           // 魔力薬（MP回復）
    RESEARCH_BOOK,  // 研究の書（拾ったその場で経験値）
    NONE            // なし
};

class Map {
private:
    static const int MAP_WIDTH = 200;   // 大きなオープンワールド
    static const int MAP_HEIGHT = 200;
    static const int VIEW_WIDTH = 40;   // 表示範囲（視界）16:9用
    static const int VIEW_HEIGHT = 22;
    
    std::vector<std::vector<TileType>> tiles;
    int playerX;
    int playerY;
    
    // マップに落ちている拾得アイテム（座標＋種類）。表示は Item_UI.png（4コマアニメ）
    std::vector<std::pair<std::pair<int, int>, MapItemType>> itemPositions;
    Sprite itemUISprite;
    
    // タイルテクスチャ
    SDL_Texture* tileTextures[11]; // 各タイルタイプのテクスチャ
    
    void generateMap();
    bool isValidPosition(int x, int y) const;
    TileType getTileAt(int x, int y) const;
    void loadTileTextures(Renderer& renderer);
    void loadItemUITexture(Renderer& renderer);
    void placeRandomItems(int count);
    std::string getTileTexturePath(TileType type) const;
    
public:
    Map();
    ~Map();
    
    // タイルテクスチャの読み込み
    void initializeTextures(Renderer& renderer);
    // Game 側の asset パスで Item_UI を再試行（プレイヤーと同じ基準で探す）
    void tryLoadItemSpriteFromPaths(Renderer& renderer, const std::vector<std::string>& fullPaths);
    
    // マップ情報
    int getWidth() const { return MAP_WIDTH; }
    int getHeight() const { return MAP_HEIGHT; }
    TileType getTile(int x, int y) const;
    
    // プレイヤー位置
    int getPlayerX() const { return playerX; }
    int getPlayerY() const { return playerY; }
    bool canMoveTo(int x, int y) const;
    void setPlayerPosition(int x, int y);
    bool movePlayer(int dx, int dy);
    
    // マップ上の拾得アイテム
    bool hasItemAt(int x, int y) const;
    MapItemType getItemTypeAt(int x, int y) const;  // その座標のアイテム種類（なければ NONE）
    bool removeItemAt(int x, int y);
    
    // カメラ（表示範囲の計算）
    void getViewBounds(int& startX, int& startY, int& endX, int& endY) const;
    
    // 表示
    void display() const;
    void updateItemAnimation(float deltaTime);  // Item_UI アニメーション更新
    void displayGraphical(Renderer& renderer); // SDL3を使ったグラフィカル表示（constを削除）
    void clearScreen() const;
};

#endif // MAP_H

