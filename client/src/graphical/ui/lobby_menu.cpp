/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Lobby menu functions implementation file
*/

#include "lobby_menu.hpp"
#include "menu_common.hpp"

static void DrawTextCentered(SDL_Renderer *r, TTF_Font *font, const char *txt, SDL_Color color, float cx, float cy)
{
    SDL_Texture* t = nullptr;
    int w = 0;
    int h = 0;

    if (!MakeTextTexture(r, font, txt, color, t, w, h))
        return;
    SDL_FRect dst{cx - w/2.f, cy - h/2.f, (float)w, (float)h};
    RenderCopyFCompat(r, t, &dst);
    SDL_DestroyTexture(t);
}

bool LobbyCreate(LobbyMenu& m, const char* fontPath, int px)
{
    m.font = TTF_OpenFont(fontPath, px);
    return m.font != nullptr;
}

void LobbyHandleEvent(const SDL_Event& ev, LobbyMenu& m)
{
    int w = 0;
    int h = 0;
    SDL_Window* win = SDL_GetWindowFromID(ev.button.windowID);

    if (ev.type == SDL_KEYDOWN) {
        if (ev.key.keysym.sym == SDLK_RETURN && m.isHost)
            m.startPressed = true;
        if (ev.key.keysym.sym == SDLK_ESCAPE)
            m.backPressed = true;
    }
    if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
        if (win)
            SDL_GetWindowSize(win, &w, &h);
        if (m.isHost) {
            if (ev.button.x > w/2)
                m.startPressed = true;
            else
                m.backPressed = true;
        } else
            m.backPressed = (ev.button.x < w/2);
    }
}

void LobbyRender(SDL_Renderer* r, const LobbyMenu& m, int screenW, int screenH)
{
    std::string title = "Lobby";

    SDL_SetRenderDrawColor(r, 15, 15, 30, 255);
    SDL_RenderClear(r);
    if (!m.code.empty())
        title += "  (code: " + m.code + ")";
    DrawTextCentered(r, m.font, title.c_str(), SDL_Color{255,255,0,255}, screenW/2.f, screenH*0.2f);
    DrawTextCentered(r, m.font, m.isHost?"Press Enter or click START to begin":"Waiting for host to start...", SDL_Color{200,200,200,255}, screenW/2.f, screenH*0.35f);
    // Draw buttons
    SDL_Rect back{screenW/2 - 300, (int)(screenH*0.7f), 240, 80};
    SDL_Rect start{screenW/2 + 60,  (int)(screenH*0.7f), 240, 80};
    SDL_SetRenderDrawColor(r, 80, 80, 120, 255);
    SDL_RenderFillRect(r, &back);
    DrawTextCentered(r, m.font, "Back", SDL_Color{255,255,255,255}, back.x + back.w/2.f, back.y + back.h/2.f);
    if (m.isHost) {
        SDL_SetRenderDrawColor(r, 60, 140, 80, 255);
        SDL_RenderFillRect(r, &start);
        DrawTextCentered(r, m.font, "Start", SDL_Color{255,255,255,255}, start.x + start.w/2.f, start.y + start.h/2.f);
    }
}

bool LobbyConsumeStart(LobbyMenu& m)
{
    bool v = m.startPressed;

    m.startPressed = false;
    return v;
}

bool LobbyConsumeBack(LobbyMenu& m)
{
    bool v = m.backPressed;

    m.backPressed = false;
    return v;
}
