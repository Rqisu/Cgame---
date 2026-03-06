#ifndef TEXT_RENDERER_H
#define TEXT_RENDERER_H

#ifdef _WIN32
#include <SDL3/SDL.h>
#else
#include <SDL3/SDL.h>
#endif
#include <string>

// 日本語対応テキスト描画（TTF/UTF-8）
// フォントは asset/fonts/ または Windows 標準フォントから読み込み
namespace TextRenderer {
    bool init(SDL_Renderer* renderer);
    void shutdown();
    bool isReady();  // フォント読み込み済みなら true

    // UTF-8 文字列を描画用テクスチャに変換。呼び出し側で SDL_DestroyTexture すること。
    SDL_Texture* createTexture(const std::string& utf8, int pixelHeight, Uint8 r, Uint8 g, Uint8 b);
}

#endif
