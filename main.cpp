#include "Game.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    Game game;
    return game.run(instance, showCommand);
}
