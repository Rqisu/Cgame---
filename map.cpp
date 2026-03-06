#include "map.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <algorithm>

#ifdef _WIN32
#define NOMINMAX  // Windowsのmin/maxマクロを無効化
#include <windows.h>
#endif

Map::Map() : playerX(MAP_WIDTH / 2), playerY(MAP_HEIGHT / 2) {
    // タイルテクスチャを初期化
    for (int i = 0; i < 11; i++) {
        tileTextures[i] = nullptr;
    }
    
    tiles.resize(MAP_HEIGHT, std::vector<TileType>(MAP_WIDTH, TileType::GRASS));
    generateMap();
    placeRandomItems(30);  // 半径15マス・建物を除いた約217マスに30個配置
}

Map::~Map() {
    for (int i = 0; i < 11; i++) {
        if (tileTextures[i]) {
            SDL_DestroyTexture(tileTextures[i]);
            tileTextures[i] = nullptr;
        }
    }
}

void Map::generateMap() {
    // オープンワールドマップ生成
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    
    // 基本地形：大部分を草原と土にする
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            // 70%が草原、30%が土
            if (rand() % 100 < 70) {
                tiles[y][x] = TileType::GRASS;
            } else {
                tiles[y][x] = TileType::DIRT;
            }
        }
    }
    
    // 木の森を生成（通常の木）
    for (int i = 0; i < 25; i++) {
        int forestX = rand() % MAP_WIDTH;
        int forestY = rand() % MAP_HEIGHT;
        int forestSize = 4 + (rand() % 8);
        
        for (int dy = -forestSize; dy <= forestSize; dy++) {
            for (int dx = -forestSize; dx <= forestSize; dx++) {
                int x = forestX + dx;
                int y = forestY + dy;
                if (isValidPosition(x, y)) {
                    int dist = dx * dx + dy * dy;
                    if (dist < forestSize * forestSize && rand() % 100 < 65) {
                        tiles[y][x] = TileType::TREE;
                    }
                }
            }
        }
    }
    
    // 赤い木の森を生成（特別な森）
    for (int i = 0; i < 8; i++) {
        int forestX = rand() % MAP_WIDTH;
        int forestY = rand() % MAP_HEIGHT;
        int forestSize = 3 + (rand() % 6);
        
        for (int dy = -forestSize; dy <= forestSize; dy++) {
            for (int dx = -forestSize; dx <= forestSize; dx++) {
                int x = forestX + dx;
                int y = forestY + dy;
                if (isValidPosition(x, y)) {
                    int dist = dx * dx + dy * dy;
                    if (dist < forestSize * forestSize && rand() % 100 < 60) {
                        tiles[y][x] = TileType::REDTREE;
                    }
                }
            }
        }
    }
    
    // 茂みをランダムに配置
    for (int i = 0; i < 100; i++) {
        int bushX = rand() % MAP_WIDTH;
        int bushY = rand() % MAP_HEIGHT;
        if (isValidPosition(bushX, bushY) && tiles[bushY][bushX] == TileType::GRASS) {
            tiles[bushY][bushX] = TileType::BUSH;
        }
    }
    
    // 川を生成（曲がりくねった川）
    for (int river = 0; river < 4; river++) {
        int startX = rand() % MAP_WIDTH;
        int startY = rand() % MAP_HEIGHT;
        int currentX = startX;
        int currentY = startY;
        int length = 40 + (rand() % 60);
        
        for (int step = 0; step < length; step++) {
            if (isValidPosition(currentX, currentY)) {
                tiles[currentY][currentX] = TileType::WATER;
                // 川の幅を広げる
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (isValidPosition(currentX + dx, currentY + dy) && rand() % 100 < 45) {
                            tiles[currentY + dy][currentX + dx] = TileType::WATER;
                        }
                    }
                }
            }
            
            // ランダムに方向を変える
            int dir = rand() % 4;
            switch (dir) {
                case 0: currentY--; break; // 上
                case 1: currentY++; break; // 下
                case 2: currentX--; break; // 左
                case 3: currentX++; break; // 右
            }
        }
    }
    
    // 岩を生成（小さな岩塊）。プレイヤー周囲1マス以内には置かない
    for (int i = 0; i < 50; i++) {
        int rockX = rand() % MAP_WIDTH;
        int rockY = rand() % MAP_HEIGHT;
        int rockSize = 1 + (rand() % 3);
        
        for (int dy = -rockSize; dy <= rockSize; dy++) {
            for (int dx = -rockSize; dx <= rockSize; dx++) {
                int x = rockX + dx;
                int y = rockY + dy;
                if (!isValidPosition(x, y)) continue;
                // プレイヤー（初期位置）の周囲1マス以内には岩を置かない
                if (std::abs(x - playerX) <= 1 && std::abs(y - playerY) <= 1) continue;
                int dist = dx * dx + dy * dy;
                if (dist < rockSize * rockSize && rand() % 100 < 55) {
                    tiles[y][x] = TileType::ROCK;
                }
            }
        }
    }
    
    // 橋を生成（川の上に橋を配置）
    for (int i = 0; i < 10; i++) {
        int bridgeX = rand() % MAP_WIDTH;
        int bridgeY = rand() % MAP_HEIGHT;
        
        // 橋の周囲に水があるかチェック
        bool nearWater = false;
        for (int dy = -2; dy <= 2; dy++) {
            for (int dx = -2; dx <= 2; dx++) {
                if (isValidPosition(bridgeX + dx, bridgeY + dy)) {
                    if (tiles[bridgeY + dy][bridgeX + dx] == TileType::WATER) {
                        nearWater = true;
                        break;
                    }
                }
            }
            if (nearWater) break;
        }
        
        if (nearWater && isValidPosition(bridgeX, bridgeY)) {
            // 橋を配置（川の上でも通れるように）
            tiles[bridgeY][bridgeX] = TileType::BRIDGE;
            // 橋の両側も橋にする
            if (isValidPosition(bridgeX + 1, bridgeY)) tiles[bridgeY][bridgeX + 1] = TileType::BRIDGE;
            if (isValidPosition(bridgeX - 1, bridgeY)) tiles[bridgeY][bridgeX - 1] = TileType::BRIDGE;
        }
    }
    
    // 家・ショップは城より多めに配置（城は1件のまま）
    const int houseRadius = 5;
    const int buildingRadius = 15;  // 城以外の建物はスポーン中心から半径15マスまで
    const int numHouses = 4;
    const int numShops = 3;
    for (int n = 0; n < numHouses; n++) {
        for (int attempt = 0; attempt < 80; attempt++) {
            int houseX = playerX + (rand() % (buildingRadius * 2 + 1)) - buildingRadius;
            int houseY = playerY + (rand() % (buildingRadius * 2 + 1)) - buildingRadius;
            if (!isValidPosition(houseX, houseY)) continue;
            if (houseX == playerX && houseY == playerY) continue;
            TileType currentTile = tiles[houseY][houseX];
            if (currentTile == TileType::GRASS || currentTile == TileType::DIRT) {
                tiles[houseY][houseX] = TileType::HOUSE;
                break;
            }
        }
    }
    for (int n = 0; n < numShops; n++) {
        for (int attempt = 0; attempt < 80; attempt++) {
            int shopX = playerX + (rand() % (buildingRadius * 2 + 1)) - buildingRadius;
            int shopY = playerY + (rand() % (buildingRadius * 2 + 1)) - buildingRadius;
            if (!isValidPosition(shopX, shopY)) continue;
            if (shopX == playerX && shopY == playerY) continue;
            TileType currentTile = tiles[shopY][shopX];
            if (currentTile == TileType::GRASS || currentTile == TileType::DIRT) {
                tiles[shopY][shopX] = TileType::SHOP;
                break;
            }
        }
    }
    
    // 城を配置（ボス戦：スポーン地点から5マス以内に1件）
    for (int attempt = 0; attempt < 50; attempt++) {
        int castleX = playerX + (rand() % (houseRadius * 2 + 1)) - houseRadius;
        int castleY = playerY + (rand() % (houseRadius * 2 + 1)) - houseRadius;
        if (!isValidPosition(castleX, castleY)) continue;
        if (castleX == playerX && castleY == playerY) continue;
        TileType currentTile = tiles[castleY][castleX];
        if (currentTile == TileType::GRASS || currentTile == TileType::DIRT) {
            tiles[castleY][castleX] = TileType::BOSS_CASTLE;
            break;
        }
    }
    
    // プレイヤーの初期位置を草原に設定
    tiles[playerY][playerX] = TileType::GRASS;
}

void Map::placeRandomItems(int count) {
    // スポーン中心から半径15マス以内（おおよそ217マス）のうち、
    // 草原・土でかつ建物でないマスにアイテムをランダムに count 個配置
    const int itemRadius = 15;
    const int radiusSq = itemRadius * itemRadius;
    int centerX = getPlayerX();
    int centerY = getPlayerY();
    int placed = 0;
    int attempts = 0;
    const int maxAttempts = count * 200;
    const MapItemType types[] = { MapItemType::RECOVERY, MapItemType::MANA, MapItemType::RESEARCH_BOOK };
    while (placed < count && attempts < maxAttempts) {
        attempts++;
        int dx = (rand() % (itemRadius * 2 + 1)) - itemRadius;
        int dy = (rand() % (itemRadius * 2 + 1)) - itemRadius;
        if (dx * dx + dy * dy > radiusSq) continue; // 半径15の円外は除外
        int x = centerX + dx;
        int y = centerY + dy;
        if (!isValidPosition(x, y)) continue;
        TileType t = getTileAt(x, y);
        // GRASS/DIRT かつ建物でない（HOUSE/SHOP/BOSS_CASTLE は除外）
        if ((t == TileType::GRASS || t == TileType::DIRT) && !hasItemAt(x, y)) {
            MapItemType choice = types[rand() % 3];
            itemPositions.push_back({ { x, y }, choice });
            placed++;
        }
    }
}

bool Map::hasItemAt(int x, int y) const {
    for (const auto& p : itemPositions) {
        if (p.first.first == x && p.first.second == y) return true;
    }
    return false;
}

MapItemType Map::getItemTypeAt(int x, int y) const {
    for (const auto& p : itemPositions) {
        if (p.first.first == x && p.first.second == y) return p.second;
    }
    return MapItemType::NONE;
}

bool Map::removeItemAt(int x, int y) {
    for (auto it = itemPositions.begin(); it != itemPositions.end(); ++it) {
        if (it->first.first == x && it->first.second == y) {
            itemPositions.erase(it);
            return true;
        }
    }
    return false;
}

TileType Map::getTileAt(int x, int y) const {
    if (isValidPosition(x, y)) {
        return tiles[y][x];
    }
    return TileType::GRASS; // 範囲外は草原として扱う
}

TileType Map::getTile(int x, int y) const {
    return getTileAt(x, y);
}

bool Map::isValidPosition(int x, int y) const {
    return x >= 0 && x < MAP_WIDTH && y >= 0 && y < MAP_HEIGHT;
}

bool Map::canMoveTo(int x, int y) const {
    if (!isValidPosition(x, y)) {
        return false;
    }
    TileType tile = tiles[y][x];
    // 水と岩は通れない（橋は通れる）
    return tile != TileType::WATER && tile != TileType::ROCK;
}

void Map::setPlayerPosition(int x, int y) {
    if (isValidPosition(x, y) && canMoveTo(x, y)) {
        playerX = x;
        playerY = y;
    }
}

bool Map::movePlayer(int dx, int dy) {
    int newX = playerX + dx;
    int newY = playerY + dy;
    
    if (canMoveTo(newX, newY)) {
        playerX = newX;
        playerY = newY;
        return true;
    }
    return false;
}

void Map::clearScreen() const {
    #ifdef _WIN32
    system("cls");
    #else
    system("clear");
    #endif
}

void Map::getViewBounds(int& startX, int& startY, int& endX, int& endY) const {
    // プレイヤーを中心とした表示範囲を計算
    startX = std::max(0, playerX - VIEW_WIDTH / 2);
    startY = std::max(0, playerY - VIEW_HEIGHT / 2);
    endX = std::min(MAP_WIDTH, startX + VIEW_WIDTH);
    endY = std::min(MAP_HEIGHT, startY + VIEW_HEIGHT);
    
    // 画面端に到達した場合の調整
    if (endX - startX < VIEW_WIDTH) {
        startX = std::max(0, endX - VIEW_WIDTH);
    }
    if (endY - startY < VIEW_HEIGHT) {
        startY = std::max(0, endY - VIEW_HEIGHT);
    }
}

std::string Map::getTileTexturePath(TileType type) const {
    switch (type) {
        case TileType::GRASS:
            return "asset/tiles/grass.png";
        case TileType::DIRT:
            return "asset/tiles/dirt.png";
        case TileType::WATER:
            return "asset/tiles/water.png";
        case TileType::TREE:
            return "asset/tiles/tree.png";
        case TileType::REDTREE:
            return "asset/tiles/redtree.png";
        case TileType::BUSH:
            return "asset/tiles/bush.png";
        case TileType::ROCK:
            return "asset/tiles/rock.png";
        case TileType::BRIDGE:
            return "asset/tiles/bridge.png";
        case TileType::HOUSE:
            return "asset/tiles/house1.png";
        case TileType::SHOP:
            return "asset/tiles/house2.png";
        case TileType::BOSS_CASTLE:
            return "asset/tiles/bosscastle.png";
        default:
            return "asset/tiles/grass.png";
    }
}

void Map::loadTileTextures(Renderer& renderer) {
    for (int i = 0; i < 11; i++) {
        TileType type = static_cast<TileType>(i);
        if (type == TileType::BOSS_CASTLE) {
            // 城（bosscastle.png）は複数パス・ファイル名を試す（実行場所によって読み込めない場合があるため）
            std::vector<std::string> castlePaths = {
                "asset/tiles/bosscastle.png",
                "asset/tiles/bosscassle.png",
                "../../asset/tiles/bosscastle.png",
                "../../asset/tiles/bosscassle.png",
                "tiles/bosscastle.png",
                "tiles/bosscassle.png"
            };
#ifdef _WIN32
            char exePath[MAX_PATH];
            if (GetModuleFileNameA(nullptr, exePath, MAX_PATH)) {
                std::string dir(exePath);
                size_t last = dir.find_last_of("\\/");
                if (last != std::string::npos) dir.resize(last + 1);
                castlePaths.push_back(dir + "asset\\tiles\\bosscastle.png");
                castlePaths.push_back(dir + "asset\\tiles\\bosscassle.png");
                castlePaths.push_back(dir + "..\\..\\asset\\tiles\\bosscastle.png");
            }
#endif
            for (const std::string& path : castlePaths) {
                tileTextures[i] = renderer.loadTexture(path);
                if (tileTextures[i]) break;
            }
            if (!tileTextures[i]) {
                std::cerr << "警告: 城タイルテクスチャの読み込みに失敗しました。asset/tiles/bosscastle.png を配置してください。" << std::endl;
            }
        } else {
            std::string path = getTileTexturePath(type);
            tileTextures[i] = renderer.loadTexture(path);
            if (!tileTextures[i]) {
                std::cerr << "警告: タイルテクスチャの読み込みに失敗しました: " << path << std::endl;
            }
        }
    }
}

void Map::loadItemUITexture(Renderer& renderer) {
    if (itemUISprite.isLoaded()) return;
    std::vector<std::string> paths = {
        "asset/Item/Item_UI.png", "asset/item/Item_UI.png", "asset/Item_UI.png",
        "Item/Item_UI.png", "item/Item_UI.png",
        "../../asset/Item/Item_UI.png", "../../asset/item/Item_UI.png", "../../asset/Item_UI.png",
        "../asset/Item/Item_UI.png", "../asset/item/Item_UI.png"
    };
#ifdef _WIN32
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH)) {
        std::string dir(exePath);
        size_t last = dir.find_last_of("\\/");
        if (last != std::string::npos) dir.resize(last + 1);
        paths.push_back(dir + "asset\\Item\\Item_UI.png");
        paths.push_back(dir + "..\\..\\asset\\Item\\Item_UI.png");
        paths.push_back(dir + "..\\asset\\Item\\Item_UI.png");
    }
#endif
    for (const std::string& path : paths) {
        if (itemUISprite.load(renderer, path, 0, 0, 4)) {
            itemUISprite.setLooping(true);
            itemUISprite.setAnimationSpeed(0.12f);
            int ts = renderer.getTileSize();
            itemUISprite.setDrawSize(ts, ts);
            return;
        }
    }
}

void Map::initializeTextures(Renderer& renderer) {
    loadTileTextures(renderer);
    loadItemUITexture(renderer);
}

void Map::tryLoadItemSpriteFromPaths(Renderer& renderer, const std::vector<std::string>& fullPaths) {
    if (itemUISprite.isLoaded()) return;
    for (const std::string& path : fullPaths) {
        if (itemUISprite.load(renderer, path, 0, 0, 4)) {
            itemUISprite.setLooping(true);
            itemUISprite.setAnimationSpeed(0.12f);
            int ts = renderer.getTileSize();
            itemUISprite.setDrawSize(ts, ts);
            return;
        }
    }
}

void Map::updateItemAnimation(float deltaTime) {
    if (itemUISprite.isLoaded()) itemUISprite.update(deltaTime);
}

void Map::display() const {
    clearScreen();
    
    int startX, startY, endX, endY;
    getViewBounds(startX, startY, endX, endY);
    
    // マップの表示（視界範囲のみ）
    for (int y = startY; y < endY; y++) {
        for (int x = startX; x < endX; x++) {
            if (x == playerX && y == playerY) {
                std::cout << '@';  // プレイヤー
            } else {
                switch (getTileAt(x, y)) {
                    case TileType::GRASS:
                        std::cout << '.';
                        break;
                    case TileType::DIRT:
                        std::cout << ',';
                        break;
                    case TileType::WATER:
                        std::cout << '~';
                        break;
                    case TileType::TREE:
                        std::cout << 'T';
                        break;
                    case TileType::REDTREE:
                        std::cout << 'R';
                        break;
                    case TileType::BUSH:
                        std::cout << 'B';
                        break;
                    case TileType::ROCK:
                        std::cout << '^';
                        break;
                    case TileType::BRIDGE:
                        std::cout << '=';
                        break;
                    case TileType::HOUSE:
                        std::cout << 'H';
                        break;
                    case TileType::SHOP:
                        std::cout << 'S';
                        break;
                    case TileType::BOSS_CASTLE:
                        std::cout << 'C';
                        break;
                }
            }
        }
        std::cout << std::endl;
    }
    
    // マップの位置情報を表示
    std::cout << "\n位置: (" << playerX << ", " << playerY << ") / (" << MAP_WIDTH << ", " << MAP_HEIGHT << ")" << std::endl;
}

void Map::displayGraphical(Renderer& renderer) {
    int startX, startY, endX, endY;
    getViewBounds(startX, startY, endX, endY);
    
    int tileSize = renderer.getTileSize();
    
    // マップの表示（視界範囲のみ）
    // ワールド座標で描画（rendererがカメラオフセットを処理）
    for (int y = startY; y < endY; y++) {
        for (int x = startX; x < endX; x++) {
            TileType tileType = getTileAt(x, y);
            int worldX = x * tileSize;
            int worldY = y * tileSize;
            
            // タイルを描画
            int tileIndex = static_cast<int>(tileType);
            if (tileTextures[tileIndex]) {
                renderer.drawTexture(tileTextures[tileIndex], worldX, worldY, tileSize, tileSize);
            } else {
                // テクスチャがない場合は色で表示
                switch (tileType) {
                    case TileType::GRASS:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 34, 139, 34, 255);
                        break;
                    case TileType::DIRT:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 139, 90, 43, 255);
                        break;
                    case TileType::WATER:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 0, 119, 190, 255);
                        break;
                    case TileType::TREE:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 0, 100, 0, 255);
                        break;
                    case TileType::REDTREE:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 139, 0, 0, 255);
                        break;
                    case TileType::BUSH:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 0, 80, 0, 255);
                        break;
                    case TileType::ROCK:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 105, 105, 105, 255);
                        break;
                    case TileType::BRIDGE:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 139, 69, 19, 255);
                        break;
                    case TileType::HOUSE:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 160, 82, 45, 255);
                        break;
                    case TileType::SHOP:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 80, 60, 120, 255);
                        break;
                    case TileType::BOSS_CASTLE:
                        renderer.drawFillRect(worldX, worldY, tileSize, tileSize, 90, 85, 100, 255);
                        break;
                }
            }
            // 拾得アイテムがあるタイルには Item_UI.png（4コマアニメ）をオーバーレイ表示
            if (hasItemAt(x, y)) {
                if (itemUISprite.isLoaded()) {
                    itemUISprite.setDrawSize(tileSize, tileSize);
                    itemUISprite.draw(renderer, worldX, worldY, -1);
                } else {
                    // テクスチャ未読み込み時は色付き四角で表示（デバッグ用）
                    int pad = tileSize / 4;
                    renderer.drawFillRect(worldX + pad, worldY + pad, tileSize - pad * 2, tileSize - pad * 2, 255, 215, 0, 255);
                }
            }
        }
    }
}

