#include <iostream>
#include "game.h"

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>

// Windows GUI アプリとしてビルド（コンソールウィンドウなし）。SDL失敗時のみ AllocConsole
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
#else
int main() {
#endif
    Game game;
    game.run();
    return 0;
}
