#include "gameOver.hpp"
#include "menu_common.hpp"
#include <iostream>

void GameOverEnter(GameOverMenu& /*m*/) {}

bool GameOverCreate(SDL_Renderer* r, GameOverMenu& m, const char* fontPath, int fontPx)
{
    m.font = TTF_OpenFont(fontPath, fontPx);
    if (!m.font) {
        std::cerr << "TTF_OpenFont: " << TTF_GetError() << "\n";
        return false;
    }

    MakeTextTexture(r, m.font, "", SDL_Color{255, 80, 80, 255}, m.textTex, m.tw, m.th);


    int titlePx = std::max(fontPx * 2, fontPx + 12);
    m.titleFont = TTF_OpenFont(fontPath, titlePx);
    if (m.titleFont) {
        MakeTextTexture(r, m.titleFont, "GAME OVER", SDL_Color{255, 80, 80, 255}, m.titleTex, m.titleTw, m.titleTh);
    }

    MakeTextTexture(r, m.font, "Press ESC or ENTER to access the menu", SDL_Color{200, 200, 200, 255}, m.subtitleTex, m.subtitleTw, m.subtitleTh);
    return true;
}

void GameOverHandleEvent(const SDL_Event& ev, GameOverMenu& m, bool& running)
{
    if (ev.type == SDL_QUIT)
        running = false;
    if (ev.type == SDL_KEYDOWN)
    {
        if (ev.key.keysym.sym == SDLK_RETURN)
        {
            m.wantsTitle = true;
        }
        else if (ev.key.keysym.sym == SDLK_ESCAPE)
        {
            m.wantsTitle = true;
        }
    }
}

void GameOverRender(SDL_Renderer* r, const GameOverMenu& m, int screenW, int screenH)
{
    SDL_SetRenderDrawColor(r, 0, 0, 0, 160);
    SDL_Rect overlay{0, 0, screenW, screenH};
    SDL_RenderFillRect(r, &overlay);
    // Draw top-left text (score/best)
    if (m.textTex) {
        const int paddingX = 12;
        const int paddingY = 12;
        SDL_Rect dst{ paddingX, paddingY, m.tw, m.th };
        SDL_RenderCopy(r, m.textTex, nullptr, &dst);
    }

    // Draw centered title and subtitle
    if (m.titleTex) {
        int cx = screenW / 2;
        int cy = screenH / 2;
        SDL_Rect dstTitle{ cx - m.titleTw/2, cy - m.titleTh - 8, m.titleTw, m.titleTh };
        SDL_RenderCopy(r, m.titleTex, nullptr, &dstTitle);
    }
    if (m.subtitleTex) {
        int cx = screenW / 2;
        int cy = screenH / 2;
        SDL_Rect dstSub{ cx - m.subtitleTw/2, cy + 8, m.subtitleTw, m.subtitleTh };
        SDL_RenderCopy(r, m.subtitleTex, nullptr, &dstSub);
    }
}

bool GameOverConsumeReturnToTitle(GameOverMenu& m)
{
    if (m.wantsTitle) {
        m.wantsTitle = false;
        return true;
    }
    return false;
}

void GameOverShutdown(GameOverMenu& m)
{
    if (m.textTex) {
        SDL_DestroyTexture(m.textTex);
        m.textTex = nullptr;
    }
    if (m.titleTex) {
        SDL_DestroyTexture(m.titleTex);
        m.titleTex = nullptr;
    }
    if (m.subtitleTex) {
        SDL_DestroyTexture(m.subtitleTex);
        m.subtitleTex = nullptr;
    }
    if (m.font) {
        TTF_CloseFont(m.font);
        m.font = nullptr;
    }
    if (m.titleFont) {
        TTF_CloseFont(m.titleFont);
        m.titleFont = nullptr;
    }
}
