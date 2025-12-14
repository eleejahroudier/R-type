/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Lobby Menu header file
*/

#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

struct LobbyMenu {
    TTF_Font* font{nullptr};
    bool isHost{false};
    std::string code;
    bool startPressed{false};
    bool backPressed{false};
};

bool LobbyCreate(LobbyMenu& m, const char* fontPath, int px);
void LobbyHandleEvent(const SDL_Event& ev, LobbyMenu& m);
void LobbyRender(SDL_Renderer* r, const LobbyMenu& m, int screenW, int screenH);
bool LobbyConsumeStart(LobbyMenu& m);
bool LobbyConsumeBack(LobbyMenu& m);
