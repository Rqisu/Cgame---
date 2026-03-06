#include "text_renderer.h"
#include <vector>
#include <fstream>
#include <iostream>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace TextRenderer {
    static SDL_Renderer* s_renderer = nullptr;
    static std::vector<unsigned char> s_fontData;
    static stbtt_fontinfo s_fontInfo;
    static bool s_fontLoaded = false;

    static int utf8Next(const char*& p) {
        unsigned char c = static_cast<unsigned char>(*p);
        if (c == 0) return -1;
        if (c < 0x80) { p++; return c; }
        if (c < 0xC2) { p++; return 0; }
        int cp = 0;
        int n = 0;
        if (c < 0xE0) { cp = c & 0x1F; n = 2; }
        else if (c < 0xF0) { cp = c & 0x0F; n = 3; }
        else if (c < 0xF8) { cp = c & 0x07; n = 4; }
        else { p++; return 0; }
        for (int i = 1; i < n; i++) {
            if ((p[i] & 0xC0) != 0x80) { p++; return 0; }
            cp = (cp << 6) | (p[i] & 0x3F);
        }
        p += n;
        return cp;
    }

    static bool loadFontFromFile(const std::string& path) {
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        if (!f) return false;
        size_t size = f.tellg();
        f.seekg(0);
        s_fontData.resize(size);
        if (!f.read(reinterpret_cast<char*>(s_fontData.data()), size)) return false;
        int offset = 0;
        if (stbtt_GetNumberOfFonts(s_fontData.data()) > 1)
            offset = stbtt_GetFontOffsetForIndex(s_fontData.data(), 0);
        if (!stbtt_InitFont(&s_fontInfo, s_fontData.data(), offset)) return false;
        s_fontLoaded = true;
        return true;
    }

    bool init(SDL_Renderer* renderer) {
        s_renderer = renderer;
        s_fontLoaded = false;
        s_fontData.clear();
        const char* paths[] = {
            "asset/fonts/NotoSansJP-Regular.ttf",
            "asset/fonts/NotoSansCJKjp-Regular.otf",
            "asset/fonts/meiryo.ttc",
            "../../asset/fonts/NotoSansJP-Regular.ttf",
        };
        for (const char* p : paths) {
            if (loadFontFromFile(p)) {
                std::cout << "[TextRenderer] フォント読み込み: " << p << std::endl;
                return true;
            }
        }
#ifdef _WIN32
        char winPath[MAX_PATH];
        if (GetWindowsDirectoryA(winPath, MAX_PATH)) {
            std::string base(winPath);
            const char* fonts[] = { "\\Fonts\\meiryo.ttc", "\\Fonts\\msgothic.ttc", "\\Fonts\\YuGothM.ttc" };
            for (const char* suf : fonts) {
                if (loadFontFromFile(base + suf)) {
                    std::cout << "[TextRenderer] Windowsフォント読み込み: " << (base + suf) << std::endl;
                    return true;
                }
            }
        }
#endif
        std::cerr << "[TextRenderer] 日本語フォントが見つかりません。asset/fonts/ に .ttf を置くか、Windowsのフォントを使用します。" << std::endl;
        return false;
    }

    void shutdown() {
        s_fontData.clear();
        s_fontLoaded = false;
        s_renderer = nullptr;
    }

    bool isReady() { return s_fontLoaded && s_renderer; }

    SDL_Texture* createTexture(const std::string& utf8, int pixelHeight, Uint8 r, Uint8 g, Uint8 b) {
        if (!s_fontLoaded || !s_renderer || utf8.empty()) return nullptr;
        float scale = stbtt_ScaleForPixelHeight(&s_fontInfo, static_cast<float>(pixelHeight));
        int ascent, descent, lineGap;
        stbtt_GetFontVMetrics(&s_fontInfo, &ascent, &descent, &lineGap);
        int baseline = static_cast<int>(ascent * scale);

        int x = 0;
        int totalW = 0;
        int minY = 0, maxY = pixelHeight;
        const char* p = utf8.c_str();
        while (*p) {
            int cp = utf8Next(p);
            if (cp < 0) break;
            int advance, lsb;
            stbtt_GetCodepointHMetrics(&s_fontInfo, cp, &advance, &lsb);
            int ix0, iy0, ix1, iy1;
            stbtt_GetCodepointBitmapBox(&s_fontInfo, cp, scale, scale, &ix0, &iy0, &ix1, &iy1);
            totalW += static_cast<int>(advance * scale);
            int y0 = baseline + iy0, y1 = baseline + iy1;
            if (y0 < minY) minY = y0;
            if (y1 > maxY) maxY = y1;
        }
        int texH = maxY - minY;
        if (texH <= 0) texH = pixelHeight;
        int texW = totalW + 2;
        if (texW <= 0) texW = 1;

        std::vector<unsigned char> pixels(texW * texH * 4, 0);
        x = 1;
        p = utf8.c_str();
        while (*p) {
            int cp = utf8Next(p);
            if (cp < 0) break;
            int w, h, xoff, yoff;
            unsigned char* bitmap = stbtt_GetCodepointBitmap(&s_fontInfo, scale, scale, cp, &w, &h, &xoff, &yoff);
            if (bitmap && w > 0 && h > 0) {
                int drawX = x + xoff;
                int drawY = baseline + yoff - minY;
                for (int row = 0; row < h; row++) {
                    int sy = drawY + row;
                    if (sy < 0 || sy >= texH) continue;
                    for (int col = 0; col < w; col++) {
                        int sx = drawX + col;
                        if (sx < 0 || sx >= texW) continue;
                        int a = bitmap[row * w + col];
                        if (a < 24) continue;
                        int idx = (sy * texW + sx) * 4;
                        pixels[idx + 0] = b;
                        pixels[idx + 1] = g;
                        pixels[idx + 2] = r;
                        pixels[idx + 3] = static_cast<unsigned char>(a);
                    }
                }
                stbtt_FreeBitmap(bitmap, nullptr);
            }
            int advance, lsb;
            stbtt_GetCodepointHMetrics(&s_fontInfo, cp, &advance, &lsb);
            x += static_cast<int>(advance * scale);
        }

        SDL_Surface* surf = SDL_CreateSurfaceFrom(texW, texH, SDL_PIXELFORMAT_BGRA8888, pixels.data(), texW * 4);
        if (!surf) return nullptr;
        SDL_Texture* tex = SDL_CreateTextureFromSurface(s_renderer, surf);
        SDL_DestroySurface(surf);
        if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        return tex;
    }
}
