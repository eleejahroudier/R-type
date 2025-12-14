#pragma once
#include <SDL.h>
#include <SDL_ttf.h>

struct GameOverMenu
{
    TTF_Font*    font{nullptr};
    SDL_Texture* textTex{nullptr};
    int          tw{0}, th{0};

    /* Centered title/subtitle */
    TTF_Font*    titleFont{nullptr};
    SDL_Texture* titleTex{nullptr};
    int          titleTw{0}, titleTh{0};
    SDL_Texture* subtitleTex{nullptr};
    int          subtitleTw{0}, subtitleTh{0};

    /* Flags */
    bool wantsRetry{false};
    bool wantsTitle{false};
};

/* Lifecycle */
void GameOverEnter(GameOverMenu& m);
bool GameOverCreate(SDL_Renderer* r, GameOverMenu& m, const char* fontPath, int fontPx);
void GameOverHandleEvent(const SDL_Event& ev, GameOverMenu& m, bool& running);
void GameOverRender(SDL_Renderer* r, const GameOverMenu& m, int screenW, int screenH);
bool GameOverConsumeReturnToTitle(GameOverMenu& m);
void GameOverShutdown(GameOverMenu& m);
