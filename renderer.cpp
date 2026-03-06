#include "renderer.h"
#include <iostream>

Renderer::Renderer(int width, int height, int tileSize)
    : window(nullptr), sdlRenderer(nullptr), screenWidth(width), screenHeight(height),
      tileSize(tileSize), cameraX(0), cameraY(0) {
}

Renderer::~Renderer() {
    if (sdlRenderer) {
        SDL_DestroyRenderer(sdlRenderer);
    }
    if (window) {
        SDL_DestroyWindow(window);
    }
    SDL_Quit();
}

bool Renderer::initialize() {
    // SDL3の初期化（SDL3ではboolを返す：成功=true、失敗=false）
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL初期化エラー: " << SDL_GetError() << std::endl;
        std::cerr << "考えられる原因:" << std::endl;
        std::cerr << "  1. SDL3.dllが見つからない（実行ファイルと同じディレクトリに配置してください）" << std::endl;
        std::cerr << "  2. ビデオドライバーの問題" << std::endl;
        std::cerr << "  3. 必要なDLLが不足している" << std::endl;
        return false;
    }
    
    std::cout << "SDL3の初期化に成功しました" << std::endl;
    
    // SDL3ではウィンドウ作成のAPIが変更
    window = SDL_CreateWindow(
        "Sword of Oath",
        screenWidth,
        screenHeight,
        SDL_WINDOW_RESIZABLE
    );
    
    if (!window) {
        std::cerr << "ウィンドウ作成エラー: " << SDL_GetError() << std::endl;
        std::cerr << "考えられる原因:" << std::endl;
        std::cerr << "  1. 画面解像度の問題" << std::endl;
        std::cerr << "  2. ウィンドウマネージャーの問題" << std::endl;
        SDL_Quit();
        return false;
    }
    
    std::cout << "ウィンドウの作成に成功しました (" << screenWidth << "x" << screenHeight << ")" << std::endl;
    
    // SDL3ではレンダラーの作成方法が変更（フラグではなく名前を指定）
    // nullptrを指定すると最適なレンダラーを自動選択
    sdlRenderer = SDL_CreateRenderer(window, nullptr);
    
    if (!sdlRenderer) {
        std::cerr << "レンダラー作成エラー: " << SDL_GetError() << std::endl;
        std::cerr << "考えられる原因:" << std::endl;
        std::cerr << "  1. グラフィックスドライバーの問題" << std::endl;
        std::cerr << "  2. ハードウェアアクセラレーションが無効" << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }
    
    std::cout << "レンダラーの作成に成功しました" << std::endl;
    
    // 論理解像度を固定（1280x720）。フルスクリーン・リサイズ時もこの解像度で描画し、
    // SDLがウィンドウいっぱいにスケールして表示する（黒余白なし）
    if (!SDL_SetRenderLogicalPresentation(sdlRenderer, screenWidth, screenHeight, SDL_LOGICAL_PRESENTATION_STRETCH)) {
        std::cerr << "論理解像度の設定に失敗: " << SDL_GetError() << std::endl;
    }
    
    return true;
}

void Renderer::clear() {
    SDL_SetRenderDrawColor(sdlRenderer, 0, 0, 0, 255);
    SDL_RenderClear(sdlRenderer);
}

void Renderer::present() {
    SDL_RenderPresent(sdlRenderer);
}

void Renderer::drawRect(int x, int y, int w, int h, int r, int g, int b, int a) {
    SDL_SetRenderDrawColor(sdlRenderer, r, g, b, a);
    SDL_FRect rect = { static_cast<float>(x - cameraX), static_cast<float>(y - cameraY), static_cast<float>(w), static_cast<float>(h) };
    SDL_RenderRect(sdlRenderer, &rect);  // SDL3ではRenderDrawRectがRenderRectに変更
}

void Renderer::drawFillRect(int x, int y, int w, int h, int r, int g, int b, int a) {
    SDL_SetRenderDrawColor(sdlRenderer, r, g, b, a);
    SDL_FRect rect = { static_cast<float>(x - cameraX), static_cast<float>(y - cameraY), static_cast<float>(w), static_cast<float>(h) };
    SDL_RenderFillRect(sdlRenderer, &rect);
}

void Renderer::drawUIRect(int x, int y, int w, int h, int r, int g, int b, int a) {
    SDL_SetRenderDrawColor(sdlRenderer, r, g, b, a);
    SDL_FRect rect = { static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h) };
    SDL_RenderRect(sdlRenderer, &rect);
}

void Renderer::drawUIFillRect(int x, int y, int w, int h, int r, int g, int b, int a) {
    SDL_SetRenderDrawColor(sdlRenderer, r, g, b, a);
    SDL_FRect rect = { static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h) };
    SDL_RenderFillRect(sdlRenderer, &rect);
}

SDL_Texture* Renderer::createRenderTargetTexture(int w, int h) {
    return SDL_CreateTexture(sdlRenderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h);
}

bool Renderer::setRenderTarget(SDL_Texture* texture) {
    return SDL_SetRenderTarget(sdlRenderer, texture);
}

void Renderer::setClipRect(int x, int y, int w, int h) {
    SDL_Rect r = { x, y, w, h };
    SDL_SetRenderClipRect(sdlRenderer, &r);
}

void Renderer::clearClipRect() {
    SDL_SetRenderClipRect(sdlRenderer, nullptr);
}

SDL_Texture* Renderer::loadTexture(const std::string& path) {
    SDL_Surface* loadedSurface = SDL_LoadSurface(path.c_str());
    if (!loadedSurface) {
        std::cerr << "テクスチャ読み込みエラー (" << path << "): " << SDL_GetError() << std::endl;
        return nullptr;
    }
    
    SDL_Texture* texture = SDL_CreateTextureFromSurface(sdlRenderer, loadedSurface);
    SDL_DestroySurface(loadedSurface);
    
    if (!texture) {
        std::cerr << "テクスチャ作成エラー: " << SDL_GetError() << std::endl;
        return nullptr;
    }
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    return texture;
}

SDL_Texture* Renderer::loadTextureWithColorKey(const std::string& path, int r, int g, int b) {
    SDL_Surface* loadedSurface = SDL_LoadSurface(path.c_str());
    if (!loadedSurface) {
        std::cerr << "テクスチャ読み込みエラー (" << path << "): " << SDL_GetError() << std::endl;
        return nullptr;
    }
    Uint32 key = SDL_MapSurfaceRGB(loadedSurface, static_cast<Uint8>(r), static_cast<Uint8>(g), static_cast<Uint8>(b));
    SDL_SetSurfaceColorKey(loadedSurface, true, key);
    
    SDL_Texture* texture = SDL_CreateTextureFromSurface(sdlRenderer, loadedSurface);
    SDL_DestroySurface(loadedSurface);
    
    if (!texture) {
        std::cerr << "テクスチャ作成エラー: " << SDL_GetError() << std::endl;
        return nullptr;
    }
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    return texture;
}

void Renderer::drawTexture(SDL_Texture* texture, int x, int y, int w, int h) {
    if (!texture) return;
    
    SDL_FRect destRect;
    destRect.x = static_cast<float>(x - cameraX);
    destRect.y = static_cast<float>(y - cameraY);
    
    if (w == -1 || h == -1) {
        float texW, texH;
        SDL_GetTextureSize(texture, &texW, &texH);  // SDL3ではGetTextureSizeがfloat型で返す
        destRect.w = texW;
        destRect.h = texH;
    } else {
        destRect.w = static_cast<float>(w);
        destRect.h = static_cast<float>(h);
    }
    
    SDL_RenderTexture(sdlRenderer, texture, nullptr, &destRect);
}

void Renderer::drawUITexture(SDL_Texture* texture, int x, int y, int w, int h) {
    if (!texture) return;
    SDL_FRect destRect;
    destRect.x = static_cast<float>(x);
    destRect.y = static_cast<float>(y);
    if (w == -1 || h == -1) {
        float texW, texH;
        SDL_GetTextureSize(texture, &texW, &texH);
        destRect.w = texW;
        destRect.h = texH;
    } else {
        destRect.w = static_cast<float>(w);
        destRect.h = static_cast<float>(h);
    }
    SDL_RenderTexture(sdlRenderer, texture, nullptr, &destRect);
}

void Renderer::drawTextureFrame(SDL_Texture* texture, int x, int y, int frameWidth, int frameHeight, int frameIndex, int destW, int destH) {
    if (!texture) return;
    
    float texWidth, texHeight;
    SDL_GetTextureSize(texture, &texWidth, &texHeight);
    int framesPerRow = frameWidth > 0 ? (static_cast<int>(texWidth) / frameWidth) : 1;
    
    int srcX = (frameIndex % framesPerRow) * frameWidth;
    int srcY = (frameIndex / framesPerRow) * frameHeight;
    
    float drawW = (destW > 0) ? static_cast<float>(destW) : static_cast<float>(frameWidth);
    float drawH = (destH > 0) ? static_cast<float>(destH) : static_cast<float>(frameHeight);
    
    SDL_FRect srcRect = { static_cast<float>(srcX), static_cast<float>(srcY), static_cast<float>(frameWidth), static_cast<float>(frameHeight) };
    SDL_FRect destRect = { static_cast<float>(x - cameraX), static_cast<float>(y - cameraY), drawW, drawH };
    
    SDL_RenderTexture(sdlRenderer, texture, &srcRect, &destRect);
}

void Renderer::drawTextureRect(SDL_Texture* texture, int x, int y, int srcX, int srcY, int srcW, int srcH, int destW, int destH) {
    if (!texture) return;
    float drawW = (destW > 0) ? static_cast<float>(destW) : static_cast<float>(srcW);
    float drawH = (destH > 0) ? static_cast<float>(destH) : static_cast<float>(srcH);
    SDL_FRect srcRect = { static_cast<float>(srcX), static_cast<float>(srcY), static_cast<float>(srcW), static_cast<float>(srcH) };
    SDL_FRect destRect = { static_cast<float>(x - cameraX), static_cast<float>(y - cameraY), drawW, drawH };
    SDL_RenderTexture(sdlRenderer, texture, &srcRect, &destRect);
}

void Renderer::setCamera(int x, int y) {
    cameraX = x;
    cameraY = y;
}

