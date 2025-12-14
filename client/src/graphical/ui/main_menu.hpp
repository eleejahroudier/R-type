#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <vector>
#include <string>

enum class MainAction
{
    None,
    CreateGame,
    Play,
    Equipment,
    Options,
    Quit
};

struct MenuItem
{
    std::string label;
    MainAction action{MainAction::None};
    SDL_FRect rect{0, 0, 0, 0};
    SDL_Texture *textTex{nullptr};
    int textW{0}, textH{0};
    bool hovered{false};
    SDL_Texture *sprite{nullptr};
};

struct MainMenu
{
    /* Assets */
    TTF_Font *font{nullptr};
    SDL_Texture *buttonSprite{nullptr};
    SDL_Texture *titleTex{nullptr};
    int titleW{0}, titleH{0};

    /* Items */
    std::vector<MenuItem> items;
    int selected{0};

    /* Layout */
    int screenW{1280}, screenH{720};
    float buttonW{460.f}, buttonH{110.f};
    float gap{18.f};

    /* Action */
    MainAction pending{MainAction::None};
};

bool MainCreate(
    SDL_Renderer *r,
    MainMenu &m,
    const char *fontPath,
    int fontPx,
    const char *buttonSpritePath,
    int screenW,
    int screenH
);

void MainHandleEvent(const SDL_Event &ev, MainMenu &m, bool &running);
void MainRender(SDL_Renderer *r, const MainMenu &m);
MainAction MainConsume(MainMenu &m);
void MainShutdown(MainMenu &m);
