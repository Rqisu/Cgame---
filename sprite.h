#ifndef SPRITE_H
#define SPRITE_H

#include "renderer.h"
#include <string>
#include <vector>

class Sprite {
private:
    SDL_Texture* texture;
    int frameWidth;
    int frameHeight;
    int totalFrames;
    int currentFrame;
    float animationSpeed;
    float animationTimer;
    bool looping;
    int drawWidth;   // 0=フレームサイズのまま。>0のとき描画をこのサイズにスケール
    int drawHeight;
    
public:
    Sprite();
    ~Sprite();
    
    // frameWidth/Height に 0 を渡すとテクスチャから自動判定（横1行の totalFrames 並び想定）
    // colorKeyR,G,B に 0～255 を渡すとその色を透過にする（アルファなしPNG用）。-1 で無効
    bool load(Renderer& renderer, const std::string& path, int frameWidth, int frameHeight, int totalFrames = 1,
              int colorKeyR = -1, int colorKeyG = -1, int colorKeyB = -1);
    // グリッド指定で読み込み（cols x rows）。1コマのサイズはテクスチャサイズから自動計算
    bool loadGrid(Renderer& renderer, const std::string& path, int cols, int rows,
                  int colorKeyR = -1, int colorKeyG = -1, int colorKeyB = -1);
    void update(float deltaTime);
    // overrideFrame >= 0 のときそのフレームを表示（止まっている時に1フレーム目を表示する用）。-1 でアニメーションの現在フレーム
    void draw(Renderer& renderer, int x, int y, int overrideFrame = -1);
    void setAnimationSpeed(float speed) { animationSpeed = speed; }
    void setLooping(bool loop) { looping = loop; }
    void setDrawSize(int w, int h) { drawWidth = w; drawHeight = h; }
    void resetAnimation() { currentFrame = 0; animationTimer = 0.0f; }
    
    int getFrameWidth() const { return frameWidth; }
    int getFrameHeight() const { return frameHeight; }
    bool isLoaded() const { return texture != nullptr; }
};

#endif // SPRITE_H

