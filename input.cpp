#include "input.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#endif

Direction Input::getInput() {
    #ifdef _WIN32
    // Windows用のキー入力処理
    if (_kbhit()) {
        int key = _getch();
        
        // 通常キー
        if (key == 'w' || key == 'W') return Direction::UP;
        if (key == 's' || key == 'S') return Direction::DOWN;
        if (key == 'a' || key == 'A') return Direction::LEFT;
        if (key == 'd' || key == 'D') return Direction::RIGHT;
        if (key == 'q' || key == 'Q') return Direction::QUIT;
        if (key == 27) return Direction::QUIT;  // ESCキー
        if (key == 'i' || key == 'I') return Direction::STATUS;
        
        // 矢印キー（特殊キーコード）
        if (key == 224) {  // 矢印キーのプレフィックス
            int arrow = _getch();
            switch (arrow) {
                case 72: return Direction::UP;    // 上矢印
                case 80: return Direction::DOWN;  // 下矢印
                case 75: return Direction::LEFT;  // 左矢印
                case 77: return Direction::RIGHT; // 右矢印
            }
        }
    }
    #endif
    
    return Direction::NONE;
}

void Input::waitForAnyKey() {
    #ifdef _WIN32
    std::cout << "\n何かキーを押してください..." << std::endl;
    _getch();
    #endif
}

