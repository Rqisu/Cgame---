#ifndef RENDERER_H
#define RENDERER_H

#ifdef _WIN32
#include <SDL3/SDL.h>
#else
#include <SDL3/SDL.h>
#endif

#include <string>

class Renderer {
private:
    SDL_Window* window;
    SDL_Renderer* sdlRenderer;
    int screenWidth;
    int screenHeight;
    int tileSize;
    
public:
    Renderer(int width = 1280, int height = 720, int tileSize = 32);
    ~Renderer();
    
    bool initialize();
    void clear();
    void present();
    
    // プリミティブ描画（ワールド座標、カメラオフセット適用）
    void drawRect(int x, int y, int w, int h, int r, int g, int b, int a = 255);
    void drawFillRect(int x, int y, int w, int h, int r, int g, int b, int a = 255);
    
    // UI描画（画面座標、カメラオフセット適用なし）
    void drawUIRect(int x, int y, int w, int h, int r, int g, int b, int a = 255);
    void drawUIFillRect(int x, int y, int w, int h, int r, int g, int b, int a = 255);
    
    // レンダーターゲット・クリップ（トランジション用）
    SDL_Texture* createRenderTargetTexture(int w, int h);
    bool setRenderTarget(SDL_Texture* texture);
    void setClipRect(int x, int y, int w, int h);
    void clearClipRect();
    
    // テクスチャ管理
    SDL_Texture* loadTexture(const std::string& path);
    // 指定色を透過にする（スプライト用。r,g,b は 0～255）
    SDL_Texture* loadTextureWithColorKey(const std::string& path, int r, int g, int b);
    void drawTexture(SDL_Texture* texture, int x, int y, int w = -1, int h = -1);
    void drawUITexture(SDL_Texture* texture, int x, int y, int w = -1, int h = -1);  // 画面座標（カメラなし）
    void drawTextureFrame(SDL_Texture* texture, int x, int y, int frameWidth, int frameHeight, int frameIndex, int destW = -1, int destH = -1);
    // テクスチャの指定矩形を描画（カメラオフセット適用）。destW/destH が -1 のときは src サイズを使用
    void drawTextureRect(SDL_Texture* texture, int x, int y, int srcX, int srcY, int srcW, int srcH, int destW = -1, int destH = -1);
    
    // ゲッター
    SDL_Renderer* getSDLRenderer() const { return sdlRenderer; }
    int getScreenWidth() const { return screenWidth; }
    int getScreenHeight() const { return screenHeight; }
    int getTileSize() const { return tileSize; }
    
    // カメラ
    void setCamera(int x, int y);
    int getCameraX() const { return cameraX; }
    int getCameraY() const { return cameraY; }
    
private:
    int cameraX;
    int cameraY;
};

#endif // RENDERER_H

