#pragma once
#include <SDL.h>
#include <SDL_ttf.h>

struct PauseMenu {
    TTF_Font* font{nullptr};
    SDL_Texture* pausedTex{nullptr};
    int pw{0}, ph{0};

    /* Flags */
    bool wantsResume{false};
    bool wantsTitle{false};
};

void PauseEnter(PauseMenu& m);
bool  PauseCreate(SDL_Renderer* r, PauseMenu& m, const char* fontPath, int fontPx);
void  PauseHandleEvent(const SDL_Event& ev, PauseMenu& m, bool& running);
void  PauseRender(SDL_Renderer* r, const PauseMenu& m, int screenW, int screenH);
bool  PauseConsumeResume(PauseMenu& m);
bool  PauseConsumeReturnToTitle(PauseMenu& m);
void  PauseShutdown(PauseMenu& m);
