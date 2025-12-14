#include "ui_controller.hpp"
#include "menu_common.hpp"

namespace graphic {
    namespace ui {

        bool UiController::init(
            SDL_Renderer* r,
            int screenW,
            int screenH,
            const char* fontPath,
            int titlePx,
            const char* buttonSpritePath,
            int pausePx)
        {
            _screenW = screenW; _screenH = screenH;
            if (!MainCreate(r, _mainMenu, fontPath, titlePx, buttonSpritePath, screenW, screenH))
                return false;
            if (!PauseCreate(r, _pauseMenu, fontPath, pausePx))
                return false;
            if (!GameOverCreate(r, _gameOver, fontPath, pausePx))
                return false;
            LobbyCreate(_lobbyMenu, fontPath, pausePx);
            return true;
        }

        void UiController::shutdown()
        {
            MainShutdown(_mainMenu);
            PauseShutdown(_pauseMenu);
            GameOverShutdown(_gameOver);
        }

        void UiController::handleEvent(const SDL_Event& ev, UiState& state, bool& running)
        {
            if (state == UiState::MainMenu) {
                MainHandleEvent(ev, _mainMenu, running);
                return;
            }
            if (state == UiState::LevelSelect) {
                if (ev.type == SDL_QUIT)
                    running = false;
                return;
            }
            if (state == UiState::InGame) {
                if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE)
                    state = UiState::Pause;
                return;
            }
            if (state == UiState::Lobby) {
                LobbyHandleEvent(ev, _lobbyMenu);
                return;
            }
            if (state == UiState::Pause) {
                PauseHandleEvent(ev, _pauseMenu, running);
                return;
            }
            if (state == UiState::GameOver) {
                GameOverHandleEvent(ev, _gameOver, running);
                return;
            }
        }

        void UiController::renderMainMenu(SDL_Renderer* r)
        {
            MainRender(r, _mainMenu);
        }

        MainAction UiController::consumeMainAction()
        {
            return MainConsume(_mainMenu);
        }

        void UiController::renderLevelSelect(SDL_Renderer* r)
        {
            SDL_SetRenderDrawColor(r, 20, 20, 20, 255);
            SDL_RenderClear(r);
        }

        void UiController::renderPause(SDL_Renderer* r)
        {
            PauseRender(r, _pauseMenu, _screenW, _screenH);
        }

        void UiController::renderGameOver(SDL_Renderer* r)
        {
            GameOverRender(r, _gameOver, _screenW, _screenH);
        }

        void UiController::setGameOverMessage(SDL_Renderer* r, const std::string& msg)
        {

            if (!_gameOver.font) return;
            if (_gameOver.textTex) {
                SDL_DestroyTexture(_gameOver.textTex);
                _gameOver.textTex = nullptr;
            }
            MakeTextTexture(r, _gameOver.font, msg.c_str(), SDL_Color{255, 200, 200, 255}, _gameOver.textTex, _gameOver.tw, _gameOver.th);
        }

        bool UiController::consumePauseResume()
        {
            return PauseConsumeResume(_pauseMenu);
        }

        bool UiController::consumeReturnToTitle()
        {
            return PauseConsumeReturnToTitle(_pauseMenu);
        }

        bool UiController::consumeGameOverReturnToTitle()
        {
            return GameOverConsumeReturnToTitle(_gameOver);
        }

        void UiController::renderHud(SDL_Renderer* r)
        {
            SDL_SetRenderDrawColor(r, 40, 40, 40, 220);
            SDL_Rect bar{0, 0, _screenW, 40};
            SDL_RenderFillRect(r, &bar);
        }

        void UiController::lobbyInit(const char* fontPath, int px)
        {
            if (!_lobbyMenu.font)
                LobbyCreate(_lobbyMenu, fontPath, px);
        }

        void UiController::lobbySetHost(bool isHost)
        {
            _lobbyMenu.isHost = isHost;
        }

        void UiController::lobbySetCode(const std::string& code)
        {
            _lobbyMenu.code = code;
        }

        void UiController::renderLobby(SDL_Renderer* r)
        {
            LobbyRender(r, _lobbyMenu, _screenW, _screenH);
        }

        bool UiController::consumeLobbyStart()
        {
            return LobbyConsumeStart(_lobbyMenu);
        }

        bool UiController::consumeLobbyBack()
        {
            return LobbyConsumeBack(_lobbyMenu);
        }
    }
}
