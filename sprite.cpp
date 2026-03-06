#include "sprite.h"

Sprite::Sprite() 
    : texture(nullptr), frameWidth(0), frameHeight(0), totalFrames(1),
      currentFrame(0), animationSpeed(0.2f), animationTimer(0.0f), looping(true),
      drawWidth(0), drawHeight(0) {
}

Sprite::~Sprite() {
    if (texture) {
        SDL_DestroyTexture(texture);
    }
}

bool Sprite::load(Renderer& renderer, const std::string& path, int frameW, int frameH, int totalFrames,
                  int colorKeyR, int colorKeyG, int colorKeyB) {
    this->totalFrames = totalFrames;
    
    if (colorKeyR >= 0 && colorKeyG >= 0 && colorKeyB >= 0)
        texture = renderer.loadTextureWithColorKey(path, colorKeyR, colorKeyG, colorKeyB);
    else
        texture = renderer.loadTexture(path);
    if (!texture) return false;
    
    if (frameW > 0 && frameH > 0) {
        this->frameWidth = frameW;
        this->frameHeight = frameH;
        return true;
    }
    // 0,0 のときテクスチャから自動判定（横に totalFrames 並びを想定）
    float texW, texH;
    SDL_GetTextureSize(texture, &texW, &texH);
    this->frameWidth = static_cast<int>(texW) / (totalFrames > 0 ? totalFrames : 1);
    this->frameHeight = static_cast<int>(texH);
    return this->frameWidth > 0 && this->frameHeight > 0;
}

bool Sprite::loadGrid(Renderer& renderer, const std::string& path, int cols, int rows,
                      int colorKeyR, int colorKeyG, int colorKeyB) {
    if (cols <= 0 || rows <= 0) return false;
    if (colorKeyR >= 0 && colorKeyG >= 0 && colorKeyB >= 0)
        texture = renderer.loadTextureWithColorKey(path, colorKeyR, colorKeyG, colorKeyB);
    else
        texture = renderer.loadTexture(path);
    if (!texture) return false;
    float texW, texH;
    SDL_GetTextureSize(texture, &texW, &texH);
    frameWidth = static_cast<int>(texW) / cols;
    frameHeight = static_cast<int>(texH) / rows;
    totalFrames = cols * rows;
    return frameWidth > 0 && frameHeight > 0;
}

void Sprite::update(float deltaTime) {
    if (totalFrames <= 1) return;
    
    animationTimer += deltaTime;
    
    if (animationTimer >= animationSpeed) {
        animationTimer = 0.0f;
        currentFrame++;
        
        if (currentFrame >= totalFrames) {
            if (looping) {
                currentFrame = 0;
            } else {
                currentFrame = totalFrames - 1;
            }
        }
    }
}

void Sprite::draw(Renderer& renderer, int x, int y, int overrideFrame) {
    if (texture) {
        int dw = drawWidth > 0 ? drawWidth : -1;
        int dh = drawHeight > 0 ? drawHeight : -1;
        int frame = (overrideFrame >= 0) ? overrideFrame : currentFrame;
        renderer.drawTextureFrame(texture, x, y, frameWidth, frameHeight, frame, dw, dh);
    }
}

