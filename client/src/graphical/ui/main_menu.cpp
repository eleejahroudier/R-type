#include "main_menu.hpp"
#include "menu_common.hpp"
#include <iostream>

static bool pointIn(const SDL_FRect& r, float x, float y)
{
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

static void buildItems(SDL_Renderer* r, MainMenu& m)
{
    m.items.clear();

    auto add = [&](const char* text, MainAction act) {
        MenuItem it;
        it.label  = text;
        it.action = act;
        MakeTextTexture(r, m.font, text, SDL_Color{255,255,255,255}, it.textTex, it.textW, it.textH);
        m.items.push_back(std::move(it));
    };

    add("Create Game",  MainAction::CreateGame);
    add("Play",         MainAction::Play);
    add("Equipment",    MainAction::Equipment);
    add("Options",      MainAction::Options);
    add("Quit",         MainAction::Quit);

    const float cx  = m.screenW * 0.5f;
    const float top = m.screenH * 0.35f;
    for (size_t i=0; i<m.items.size(); ++i) {
        m.items[i].rect = SDL_FRect{
            cx - m.buttonW/2.f,
            top + float(i) * (m.buttonH + m.gap),
            m.buttonW, m.buttonH
        };
    }
}

bool MainCreate(
    SDL_Renderer *r,
    MainMenu &m,
    const char *fontPath,
    int fontPx,
    const char *buttonSpritePath,
    int screenW,
    int screenH)
{
    m.screenW = screenW;
    m.screenH = screenH;
    m.font = TTF_OpenFont(fontPath, fontPx);
    if (!m.font) {
        std::cerr << "TTF_OpenFont: " << TTF_GetError() << "\n";
        return false;
    }
    m.buttonSprite = LoadTexture(r, buttonSpritePath);
    if (!m.buttonSprite)
        return false;
    MakeTextTexture(r, m.font, "R-TYPE", SDL_Color{255, 255, 0, 255}, m.titleTex, m.titleW, m.titleH);
    buildItems(r, m);
    return true;
}

void MainHandleEvent(const SDL_Event &ev, MainMenu &m, bool &running)
{
    if (ev.type == SDL_QUIT) {
        running = false;
        return;
    }
    if (ev.type == SDL_MOUSEMOTION) {
        float mx = (float)ev.motion.x, my = (float)ev.motion.y;
        for (size_t i = 0; i < m.items.size(); i++) {
            m.items[i].hovered = pointIn(m.items[i].rect, mx, my);
            if (m.items[i].hovered)
                m.selected = (int)i;
        }
    }
    if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
        float mx = (float)ev.button.x, my = (float)ev.button.y;
        for (auto &it : m.items)
            if (pointIn(it.rect, mx, my))
            {
                m.pending = it.action;
                SDL_Log("MainMenu: click -> %s", it.label.c_str());
                break;
            }
    }
    if (ev.type == SDL_KEYDOWN) {
        switch (ev.key.keysym.sym)  {
            case SDLK_UP:
            case SDLK_w:
                m.selected = (m.selected + (int)m.items.size() - 1) % (int)m.items.size();
                break;
            case SDLK_DOWN:
            case SDLK_s:
                m.selected = (m.selected + 1) % (int)m.items.size();
                break;
            case SDLK_RETURN:
            case SDLK_SPACE:
                if (!m.items.empty()) {
                    m.pending = m.items[m.selected].action;
                    SDL_Log("MainMenu: key -> %s", m.items[m.selected].label.c_str());
                }
                break;
            case SDLK_ESCAPE:
                m.pending = MainAction::Quit;
                SDL_Log("MainMenu: key -> Quit");
                break;
        }
    }
}

void MainRender(SDL_Renderer *r, const MainMenu &m)
{
    SDL_SetRenderDrawColor(r, 10, 20, 40, 255);
    SDL_RenderClear(r);

    if (m.titleTex) {
        SDL_FRect d{(float)m.screenW / 2.f - m.titleW / 2.f, m.screenH * 0.14f, (float)m.titleW, (float)m.titleH};
        RenderCopyFCompat(r, m.titleTex, &d);
    }
    for (size_t i = 0; i < m.items.size(); ++i) {
        const auto &it = m.items[i];

        if ((int)i == m.selected || it.hovered) {
            if (m.buttonSprite) SDL_SetTextureColorMod(m.buttonSprite, 220, 220, 255);
        } else {
            if (m.buttonSprite) SDL_SetTextureColorMod(m.buttonSprite, 255, 255, 255);
        }
        if (m.buttonSprite)
            RenderCopyFCompat(r, m.buttonSprite, &it.rect);
        RenderTextCentered(r, it.textTex, it.textW, it.textH, it.rect);
    }
}

MainAction MainConsume(MainMenu &m)
{
    MainAction a = m.pending;
    m.pending = MainAction::None;
    return a;
}

void MainShutdown(MainMenu &m)
{
    for (auto &it : m.items) {
        if (it.textTex) {
            SDL_DestroyTexture(it.textTex);
            it.textTex = nullptr;
        }
    }
    m.items.clear();
    if (m.titleTex) {
        SDL_DestroyTexture(m.titleTex);
        m.titleTex = nullptr;
    }
    if (m.buttonSprite) {
        SDL_DestroyTexture(m.buttonSprite);
        m.buttonSprite = nullptr;
    }
    if (m.font) {
        TTF_CloseFont(m.font);
        m.font = nullptr;
    }
}
