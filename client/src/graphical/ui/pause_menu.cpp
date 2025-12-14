#include "pause_menu.hpp"
#include "menu_common.hpp"
#include <iostream>

void PauseEnter(PauseMenu& /*m*/) {}

bool PauseCreate(SDL_Renderer* r, PauseMenu& m, const char* fontPath, int fontPx)
{
    m.font = TTF_OpenFont(fontPath, fontPx);
    if (!m.font) {
        std::cerr << "TTF_OpenFont: " << TTF_GetError() << "\n";
        return false;
    }
    MakeTextTexture(r, m.font, "Paused - ESC to resume\nENTER to Title", SDL_Color{255, 255, 0, 255}, m.pausedTex, m.pw, m.ph);
    return true;
}

void PauseHandleEvent(const SDL_Event &ev, PauseMenu &m, bool &running)
{
    if (ev.type == SDL_QUIT)
        running = false;
    if (ev.type == SDL_KEYDOWN) {
        if (ev.key.keysym.sym == SDLK_ESCAPE)
            m.wantsResume = true;
        if (ev.key.keysym.sym == SDLK_RETURN)
            m.wantsTitle = true;
    }
}

void PauseRender(SDL_Renderer *r, const PauseMenu &m, int sw, int sh)
{
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 160);
    SDL_FRect full{0, 0, (float)sw, (float)sh};
    SDL_RenderFillRectF(r, &full);
    if (m.pausedTex) {
        SDL_FRect d{sw * 0.5f - m.pw / 2.f, sh * 0.3f, (float)m.pw, (float)m.ph};
        RenderCopyFCompat(r, m.pausedTex, &d);
    }
}

bool PauseConsumeResume(PauseMenu &m)
{
    bool b = m.wantsResume;
    m.wantsResume = false;
    return b;
}

bool PauseConsumeReturnToTitle(PauseMenu &m)
{
    bool b = m.wantsTitle;
    m.wantsTitle = false;
    return b;
}

void PauseShutdown(PauseMenu &m)
{
    if (m.pausedTex) {
        SDL_DestroyTexture(m.pausedTex);
        m.pausedTex = nullptr;
    }
    if (m.font) {
        TTF_CloseFont(m.font);
        m.font = nullptr;
    }
}
